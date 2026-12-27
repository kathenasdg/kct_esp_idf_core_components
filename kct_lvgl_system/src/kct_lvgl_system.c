///
/// @file kct_lvgl_system.c
///
/// @brief LVGL 9 display flush, touch polling and simple widget helpers.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_resource_configuration.h"

#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "esp_heap_caps.h"
#include "kct_cpu_memory.h"
#include "esp_timer.h"
#include "driver/gpio.h"

#include "kct_lvgl_system.h"
#include "kct_lvgl_system_flush_internal.h"

// The managed LVGL component owns its build settings. Check dual-unit requests against its public configuration.
#if defined(LV_DRAW_SW_DRAW_UNIT_CNT) && defined(LV_USE_OS) && defined(LV_OS_FREERTOS)
_Static_assert(KCT_LVGL_DRAW_UNITS != 2 || (LV_DRAW_SW_DRAW_UNIT_CNT == 2 && LV_USE_OS == LV_OS_FREERTOS),
    "Configure LVGL for two software draw units and FreeRTOS before selecting KCT_LVGL_DRAW_UNITS=2");
#else
_Static_assert(KCT_LVGL_DRAW_UNITS != 2, "The LVGL configuration does not expose dual software draw units");
#endif

enum
{
    // Keep serial draw buffers near the selected resource-profile budget. Applications may explicitly request up to 128
    // rows when appropriate.
    KCT_LVGL_SYSTEM_DEFAULT_BUFFER_BYTES = KCT_LVGL_BUFFER_BYTES,
    KCT_LVGL_SYSTEM_MINIMUM_ROWS = 8,
    KCT_LVGL_SYSTEM_MAXIMUM_ROWS = 128,
    KCT_LVGL_SYSTEM_MAXIMUM_POLL_MILLISECONDS = 20
};

/// @brief Check ownership without dereferencing a stale display after teardown.
static bool kct_lvgl_system_is_active(const kct_lvgl_system *ui)
{
    return ui != NULL && ui->initialized && lv_is_initialized() && ui->lvgl_display != NULL &&
        lv_display_get_default() == ui->lvgl_display && lv_display_get_driver_data(ui->lvgl_display) == ui;
}

/// @brief Give LVGL a millisecond clock without a separate software timer.
static uint32_t kct_lvgl_system_clock_milliseconds(void)
{
    return (uint32_t)((uint64_t)esp_timer_get_time() / 1000u);
}

/// @brief Move a completed RGB565 LVGL area to the hardware controller.
/// @details The drawing buffer belongs to LVGL and is valid until flush_ready. All coordinates are checked before they
/// are converted to unsigned values. Even a failed write must signal ready to prevent LVGL from hanging.
static void kct_lvgl_system_flush(lv_display_t *lvgl_display, const lv_area_t *area, uint8_t *pixel_bytes)
{
    kct_lvgl_system *ui = lv_display_get_driver_data(lvgl_display);
    if(ui == NULL || ui->lvgl_display != lvgl_display || ui->display == NULL || area == NULL || pixel_bytes == NULL)
    {
        lv_display_flush_ready(lvgl_display);

        return;
    }

    if(KCT_LVGL_ASYNC_FLUSH && !ui->rgb_direct_rendering_enabled)
    {
        kct_lvgl_system_wait_for_flush(lvgl_display);
    }

    if(ui->last_error == ESP_OK)
    {
        if(area->x1 < 0 || area->y1 < 0 || area->x2 < area->x1 || area->y2 < area->y1 ||
            area->x2 >= ui->display->active_width_pixels || area->y2 >= ui->display->active_height_pixels)
        {
            ui->last_error = ESP_ERR_INVALID_ARG;
        }
        else if(ui->rgb_direct_rendering_enabled)
        {
            // In direct mode LVGL draws at native framebuffer coordinates. Publish dirty rows from the exact borrowed
            // base, not a packed rectangle or a byte-swapped copy.
            if(pixel_bytes != ui->draw_buffer)
            {
                ui->last_error = ESP_ERR_INVALID_ARG;
            }
            else
            {
                ui->last_error =
                    kct_display_with_mcu_devices_rgb_flush_framebuffer(ui->display, (const uint16_t *)ui->draw_buffer,
                        (uint16_t)area->x1, (uint16_t)area->y1, (uint16_t)area->x2, (uint16_t)area->y2);
            }
        }
        else
        {
            size_t width = (size_t)(area->x2 - area->x1 + 1);
            size_t height = (size_t)(area->y2 - area->y1 + 1);
            if(height > SIZE_MAX / width)
            {
                ui->last_error = ESP_ERR_INVALID_SIZE;
            }
            else
            {
                // A partial LVGL buffer is tightly packed, in native RGB565. It is suitably aligned by heap_caps_malloc
                // below.
                const uint16_t *pixels = (const uint16_t *)pixel_bytes;
                if(KCT_LVGL_ASYNC_FLUSH && kct_lvgl_system_submit_flush(ui, area, pixels, width, height))
                {
                    return;
                }
                ui->last_error = kct_display_with_mcu_devices_draw_rgb565(ui->display, (uint16_t)area->x1,
                    (uint16_t)area->y1, (uint16_t)area->x2, (uint16_t)area->y2, pixels, width * height);
            }
        }
    }

    lv_display_flush_ready(lvgl_display);
}

/// @brief Read one primary touch contact, returning released on a bad read.
/// @note Only the single task calling lv_timer_handler may read input here.
static void kct_lvgl_system_read_touch(lv_indev_t *input, lv_indev_data_t *data)
{
    kct_lvgl_system *ui = lv_display_get_driver_data(lv_indev_get_display(input));
    data->state = LV_INDEV_STATE_RELEASED;
    if(ui == NULL || ui->lvgl_input != input || ui->touch == NULL)
    {
        return;
    }

    // The supported board uses a falling-edge GT911 interrupt. A periodic fallback also checks for missed pulses and
    // unexpected pin states. Never suppress polling during a held finger: release must be detected.
    const uint32_t now_milliseconds = kct_lvgl_system_clock_milliseconds();
    if(ui->touch_interrupt_aware && !ui->touch_was_pressed &&
        (uint32_t)(now_milliseconds - ui->last_touch_read_milliseconds) < ui->touch_idle_fallback_milliseconds &&
        gpio_get_level(ui->touch->gt911_interrupt_gpio_number) != 0)
    {
        return;
    }
    ui->last_touch_read_milliseconds = now_milliseconds;
    kct_touch_controllers_point points[1] = {0};
    size_t count = 0u;
    esp_err_t result = kct_touch_display_and_mcu_development_devices_read_touch_points(ui->touch, points, 1u, &count);
    if(result != ESP_OK)
    {
        // A read error does not leave LVGL thinking the screen is held.
        if(ui->last_error == ESP_OK)
        {
            ui->last_error = result;
        }

        return;
    }

    if(count == 0u || !points[0].is_pressed)
    {
        ui->touch_was_pressed = false;
        return;
    }
    ui->touch_was_pressed = true;

    // Touch coordinates have already been mapped to the active orientation by the KCT touch controller. Clamp for
    // malformed controller reports.
    const uint16_t width = ui->display->active_width_pixels;
    const uint16_t height = ui->display->active_height_pixels;
    if(width == 0u || height == 0u)
    {
        ui->last_error = ESP_ERR_INVALID_SIZE;
        return;
    }

    data->point.x = points[0].x_position < width ? points[0].x_position : width - 1u;
    data->point.y = points[0].y_position < height ? points[0].y_position : height - 1u;
    data->state = LV_INDEV_STATE_PRESSED;
}

/// @brief Clean up an unsuccessful initialisation without touching the panel.
static esp_err_t kct_lvgl_system_release_lvgl_objects(kct_lvgl_system *ui)
{
    if(ui->lvgl_input != NULL)
    {
        lv_indev_delete(ui->lvgl_input);
        ui->lvgl_input = NULL;
    }

    if(ui->lvgl_display != NULL)
    {
        lv_display_delete(ui->lvgl_display);
        ui->lvgl_display = NULL;
    }

    if(KCT_LVGL_ASYNC_FLUSH)
        kct_lvgl_system_release_flush_buffer(ui);
    if(ui->draw_buffer != NULL)
    {
        if(ui->rgb_direct_rendering_enabled)
        {
            esp_err_t result =
                kct_display_with_mcu_devices_rgb_release_framebuffer(ui->display, (const uint16_t *)ui->draw_buffer);
            if(result != ESP_OK)
                return result;
        }
        else
        {
            heap_caps_free(ui->draw_buffer);
        }
        ui->draw_buffer = NULL;
    }

    ui->draw_buffer_bytes = 0u;
    ui->rgb_direct_rendering_enabled = false;

    return ESP_OK;
}

/// @brief Release LVGL after failed startup, preserving any cleanup error.
static esp_err_t kct_lvgl_system_initialize_failed(kct_lvgl_system *ui, esp_err_t startup_error)
{
    esp_err_t result = kct_lvgl_system_release_lvgl_objects(ui);
    lv_deinit();

    return result == ESP_OK ? startup_error : result;
}

/// @brief Register a KCT panel and optional touch input with LVGL 9.
esp_err_t kct_lvgl_system_initialize(kct_lvgl_system *ui, kct_display_with_mcu_devices *display,
    kct_touch_display_and_mcu_development_devices *touch, uint16_t buffer_rows)
{
    if(ui == NULL || display == NULL || !display->initialized || display->active_width_pixels == 0u ||
        display->active_height_pixels == 0u)
    {
        return ESP_ERR_INVALID_ARG;
    }

    if(ui->initialized || lv_is_initialized())
    {
        return ESP_ERR_INVALID_STATE;
    }

    if(touch != NULL && (!touch->initialized || &touch->display_device != display))
    {
        return ESP_ERR_INVALID_ARG;
    }

    const bool direct_rgb = display->configuration.bus == KCT_DISPLAY_WITH_MCU_DEVICES_BUS_RGB;
    if(!direct_rgb && buffer_rows > KCT_LVGL_SYSTEM_MAXIMUM_ROWS)
    {
        return ESP_ERR_INVALID_ARG;
    }

    // Keep the panel and its I2C bus under the caller's ownership. This object owns LVGL registrations and serial
    // buffers, or borrows RGB.
    memset(ui, 0, sizeof(*ui));
    ui->display = display;
    ui->touch = touch;
    const size_t row_bytes = (size_t)display->active_width_pixels * 2u;
    size_t buffer_size = 0u;
    if(direct_rgb)
    {
        uint16_t *framebuffer = NULL;
        esp_err_t result = kct_display_with_mcu_devices_rgb_acquire_framebuffer(display, &framebuffer, &buffer_size);
        if(result != ESP_OK)
        {
            return result;
        }
        ui->draw_buffer = (uint8_t *)framebuffer;
        ui->draw_buffer_bytes = buffer_size;
        ui->rgb_direct_rendering_enabled = true;
    }
    else
    {
        // Derive the automatic row count from the *actual* panel width. This avoids reserving a full 128-row canvas on
        // wide RGB565 displays.
        size_t rows = buffer_rows;
        if(rows == 0u)
        {
            rows = KCT_LVGL_SYSTEM_DEFAULT_BUFFER_BYTES / row_bytes;
            if(rows < KCT_LVGL_SYSTEM_MINIMUM_ROWS)
            {
                rows = KCT_LVGL_SYSTEM_MINIMUM_ROWS;
            }

            if(rows > KCT_LVGL_SYSTEM_MAXIMUM_ROWS)
            {
                rows = KCT_LVGL_SYSTEM_MAXIMUM_ROWS;
            }
        }

        if(rows > display->active_height_pixels)
        {
            rows = display->active_height_pixels;
        }

        buffer_size = row_bytes * rows;

        while(rows != 0u)
        {
            // The serial display copies pixels into its own DMA buffer.
            ui->draw_buffer = kct_cpu_memory_allocate(1u, buffer_size, !KCT_LVGL_INTERNAL_FIRST, false);

            if(ui->draw_buffer != NULL)
            {
                break;
            }
            // Smaller buffers remain fully supported under memory pressure.
            rows /= 2u;
            buffer_size = row_bytes * rows;
        }

        if(ui->draw_buffer == NULL)
        {
            return ESP_ERR_NO_MEM;
        }

        ui->draw_buffer_bytes = buffer_size;
    }
    ui->last_error = ESP_OK;

    lv_init();
    // Check the real LVGL stride and alignment before registering native scanout memory. A padded LVGL row cannot alias
    // a tightly packed LCD.
    if(direct_rgb &&
        (lv_draw_buf_width_to_stride(display->active_width_pixels, LV_COLOR_FORMAT_RGB565) != row_bytes ||
            lv_draw_buf_align(ui->draw_buffer, LV_COLOR_FORMAT_RGB565) != ui->draw_buffer || buffer_size > UINT32_MAX ||
            buffer_size != row_bytes * display->active_height_pixels))
    {
        return kct_lvgl_system_initialize_failed(ui, ESP_ERR_NOT_SUPPORTED);
    }

    lv_tick_set_cb(kct_lvgl_system_clock_milliseconds);
    ui->lvgl_display = lv_display_create(display->active_width_pixels, display->active_height_pixels);
    if(ui->lvgl_display == NULL)
    {
        return kct_lvgl_system_initialize_failed(ui, ESP_ERR_NO_MEM);
    }

    lv_display_set_driver_data(ui->lvgl_display, ui);
    lv_display_set_color_format(ui->lvgl_display, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(ui->lvgl_display, ui->draw_buffer, NULL, ui->draw_buffer_bytes,
        direct_rgb ? LV_DISPLAY_RENDER_MODE_DIRECT : LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(ui->lvgl_display, kct_lvgl_system_flush);

    if(touch != NULL)
    {
        ui->lvgl_input = lv_indev_create();
        if(ui->lvgl_input == NULL)
        {
            return kct_lvgl_system_initialize_failed(ui, ESP_ERR_NO_MEM);
        }

        lv_indev_set_type(ui->lvgl_input, LV_INDEV_TYPE_POINTER);
        lv_indev_set_display(ui->lvgl_input, ui->lvgl_display);
        lv_indev_set_read_cb(ui->lvgl_input, kct_lvgl_system_read_touch);
    }

    ui->initialized = true;
    if(KCT_LVGL_ASYNC_FLUSH && !direct_rgb)
    {
        kct_lvgl_system_start_flush_worker(ui);
    }

    // The QSPI controller owns its two DMA buffers from display startup. LVGL borrows the display; it must not allocate
    // or free those buffers.
    return ESP_OK;
}

/// @brief Provide the common combined-controller setup in a single call.
esp_err_t kct_lvgl_system_initialize_touch_display(kct_lvgl_system *ui,
    kct_touch_display_and_mcu_development_devices *touch_display)
{
    if(touch_display == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    return kct_lvgl_system_initialize(ui, &touch_display->display_device, touch_display, 0u);
}

/// @brief Enable optional GT911 pin checks between ordinary I2C reads.
esp_err_t kct_lvgl_system_set_touch_interrupt_aware(kct_lvgl_system *ui, bool enabled,
    uint16_t idle_fallback_milliseconds)
{
    if(!kct_lvgl_system_is_active(ui))
    {
        return ESP_ERR_INVALID_STATE;
    }

    if(enabled &&
        (ui->touch == NULL || !ui->touch->gt911_touch_interrupt_ready ||
            ui->touch->detected_touch_controller != KCT_TOUCH_CONTROLLERS_CONTROLLER_GT911 ||
            !GPIO_IS_VALID_GPIO(ui->touch->gt911_interrupt_gpio_number)))
    {
        return ESP_ERR_NOT_SUPPORTED;
    }

    ui->touch_interrupt_aware = enabled;
    ui->touch_idle_fallback_milliseconds = idle_fallback_milliseconds == 0u ? 100u : idle_fallback_milliseconds;
    ui->last_touch_read_milliseconds = kct_lvgl_system_clock_milliseconds();

    return ESP_OK;
}

/// @brief Offer the same graphics API for displays without touch.
esp_err_t kct_lvgl_system_initialize_display(kct_lvgl_system *ui, kct_display_with_mcu_devices *display)
{
    return kct_lvgl_system_initialize(ui, display, NULL, 0u);
}

/// @brief Run LVGL once and tell the caller when to run it again.
static esp_err_t kct_lvgl_system_process_internal(kct_lvgl_system *ui, uint32_t *next_delay_milliseconds,
    bool timer_driven, bool defer_flush)
{
    if(!kct_lvgl_system_is_active(ui))
    {
        return ESP_ERR_INVALID_STATE;
    }

    if(ui->last_error != ESP_OK)
    {
        return ui->last_error;
    }

    // A preceding deferred call may still own the last draw buffer.
    if(KCT_LVGL_ASYNC_FLUSH && !ui->rgb_direct_rendering_enabled)
    {
        if(defer_flush)
        {
            if(!kct_lvgl_system_poll_flush(ui->lvgl_display))
            {
                if(next_delay_milliseconds != NULL)
                    *next_delay_milliseconds = 1u;
                return ui->last_error;
            }
        }
        else
        {
            kct_lvgl_system_wait_for_flush(ui->lvgl_display);
        }

        if(ui->last_error != ESP_OK)
        {
            return ui->last_error;
        }
    }

    uint32_t suggested_delay = lv_timer_handler();
    // Collect the final area unless the owner explicitly defers completion.
    if(!defer_flush && KCT_LVGL_ASYNC_FLUSH && !ui->rgb_direct_rendering_enabled)
    {
        kct_lvgl_system_wait_for_flush(ui->lvgl_display);
    }

    if(next_delay_milliseconds != NULL)
    {
        if(suggested_delay == 0u)
        {
            suggested_delay = 1u;
        }
        // Touch still requires polling unless the application supplies a complete interrupt-driven input
        // implementation. Do not change its latency.
        const uint32_t maximum_delay =
            timer_driven && ui->touch == NULL ? 1000u : KCT_LVGL_SYSTEM_MAXIMUM_POLL_MILLISECONDS;
        *next_delay_milliseconds = suggested_delay > maximum_delay ? maximum_delay : suggested_delay;
    }

    return ui->last_error;
}

esp_err_t kct_lvgl_system_process(kct_lvgl_system *ui, uint32_t *next_delay_milliseconds)
{
    return kct_lvgl_system_process_internal(ui, next_delay_milliseconds, false, false);
}

esp_err_t kct_lvgl_system_process_with_extended_delay(kct_lvgl_system *ui, uint32_t *next_delay_milliseconds)
{
    return kct_lvgl_system_process_internal(ui, next_delay_milliseconds, true, false);
}

esp_err_t kct_lvgl_system_process_with_deferred_flush(kct_lvgl_system *ui, uint32_t *next_delay_milliseconds)
{
    return kct_lvgl_system_process_internal(ui, next_delay_milliseconds, true, true);
}

esp_err_t kct_lvgl_system_complete_flush(kct_lvgl_system *ui)
{
    if(!kct_lvgl_system_is_active(ui))
    {
        return ESP_ERR_INVALID_STATE;
    }

    if(KCT_LVGL_ASYNC_FLUSH && !ui->rgb_direct_rendering_enabled)
    {
        kct_lvgl_system_wait_for_flush(ui->lvgl_display);
    }

    return ui->last_error;
}

/// @brief Release LVGL memory without shutting down caller-owned hardware.
esp_err_t kct_lvgl_system_deinitialize(kct_lvgl_system *ui)
{
    if(!kct_lvgl_system_is_active(ui))
    {
        return ESP_ERR_INVALID_STATE;
    }

    if(KCT_LVGL_ASYNC_FLUSH && !ui->rgb_direct_rendering_enabled)
    {
        kct_lvgl_system_stop_flush_worker(ui);
    }

    esp_err_t result = kct_lvgl_system_release_lvgl_objects(ui);
    if(result != ESP_OK)
    {
        return result;
    }

    lv_deinit();
    memset(ui, 0, sizeof(*ui));

    return ESP_OK;
}

/// @brief Create a plain centred button and its LVGL-owned text label.
lv_obj_t *kct_lvgl_system_create_button(kct_lvgl_system *ui, const char *label, uint16_t width, uint16_t height)
{
    if(!kct_lvgl_system_is_active(ui) || label == NULL || width == 0u || height == 0u)
    {
        return NULL;
    }

    lv_obj_t *button = lv_button_create(lv_screen_active());
    if(button == NULL)
    {
        return NULL;
    }

    lv_obj_set_size(button, width, height);
    lv_obj_center(button);
    lv_obj_t *text = lv_label_create(button);
    if(text == NULL)
    {
        lv_obj_delete(button);
        return NULL;
    }

    lv_label_set_text(text, label);
    lv_obj_center(text);

    return button;
}

/// @brief Allow application colour changes without needing LVGL style code.
esp_err_t kct_lvgl_system_set_button_colour(lv_obj_t *button, uint32_t rgb)
{
    if(button == NULL || rgb > 0xFFFFFFu)
    {
        return ESP_ERR_INVALID_ARG;
    }

    lv_obj_set_style_bg_color(button, lv_color_hex(rgb), LV_PART_MAIN);

    return ESP_OK;
}

// End of file.
