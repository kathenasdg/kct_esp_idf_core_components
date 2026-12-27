///
/// @file kct_lvgl_system.h
///
/// @brief Simple LVGL 9 graphics on KCT display and touch controllers.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#include "lvgl.h"

#include "kct_display_with_mcu_devices.h"
#include "kct_touch_display_and_mcu_development_devices.h"

/// @brief Holds all resources for one LVGL display and optional touch input.
/// @note The application owns this object, and the hardware controllers. Keep each hardware controller alive until
/// kct_lvgl_system_deinitialize finishes.
/// @note KCT owns LVGL initialisation, the default display and its driver data until deinitialisation.
/// @note Run all LVGL functions from a single application task. Only one KCT LVGL instance can be active at a time.
typedef struct
{
    kct_display_with_mcu_devices *display; ///< Borrowed hardware display.
    kct_touch_display_and_mcu_development_devices *touch; ///< Optional borrowed touch device.
    struct kct_lvgl_flush_state *flush; ///< Private state allocated only for asynchronous transfers.
    lv_display_t *lvgl_display; ///< LVGL-owned display registration.
    lv_indev_t *lvgl_input; ///< Optional LVGL touch registration.
    uint8_t *draw_buffer; ///< Owned partial buffer or borrowed RGB framebuffer.
    size_t draw_buffer_bytes; ///< Drawing buffer size in bytes.
    esp_err_t last_error; ///< First error during a display or touch update.
    uint32_t last_touch_read_milliseconds; ///< Last actual I2C input sample.
    uint16_t touch_idle_fallback_milliseconds; ///< Idle read interval, in milliseconds.
    /// @brief True while borrowing the RGB panel framebuffer.
    bool rgb_direct_rendering_enabled;
    bool initialized; ///< True after successful setup.
    bool touch_interrupt_aware; ///< Optional GT911 interrupt-aware polling.
    bool touch_was_pressed; ///< Keep contact release checks responsive.
} kct_lvgl_system;

/// @brief Start LVGL on an existing display with optional touch.
/// @details The display and touch are already initialised by the application. Set touch to NULL for a screen without a
/// touch controller. The same display must be owned by the supplied touch-display instance, if present.
/// @param ui A zero-initialised caller-owned graphics object.
/// @param display An initialised KCT display that remains owned by the caller.
/// @param touch An optional initialised KCT display-with-touch-and-MCU device.
/// @param buffer_rows Number of screen rows in the partial drawing buffer. Zero selects the resource-profile size for
/// serial displays. CPU drawing buffers prefer PSRAM unless KCT_LVGL_INTERNAL_FIRST is enabled. If the preferred heap
/// is full, the ordinary heap is tried, then fewer rows. Native asynchronous DMA buffers remain internal. For RGB
/// panels, this parameter is ignored: the driver-owned full framebuffer is mandatory. RGB direct mode is
/// single-buffered and can exhibit tearing. No RGB partial-buffer fallback is provided. Do not rotate or reconfigure
/// the LVGL display or write to the panel independently while it is attached.
/// @return ESP_OK or an ESP-IDF error; no hardware ownership changes.
esp_err_t kct_lvgl_system_initialize(kct_lvgl_system *ui, kct_display_with_mcu_devices *display,
    kct_touch_display_and_mcu_development_devices *touch, uint16_t buffer_rows);

/// @brief Start LVGL with touch using a combined YAML-configured controller.
/// @note The caller must initialise and later deinitialise the controller.
esp_err_t kct_lvgl_system_initialize_touch_display(kct_lvgl_system *ui,
    kct_touch_display_and_mcu_development_devices *touch_display);

/// @brief Start LVGL for a display that has no touch input.
esp_err_t kct_lvgl_system_initialize_display(kct_lvgl_system *ui, kct_display_with_mcu_devices *display);

/// @brief Optionally avoid repeated I2C reads while a GT911 is idle.
/// @details Requires the GT911 reset sequence to have prepared the INT pin. Active touches continue to be polled
/// normally to detect release. A periodic fallback prevents one missed interrupt blocking further touches.
/// @note Disabled by default; verify interrupt polarity on real hardware.
esp_err_t kct_lvgl_system_set_touch_interrupt_aware(kct_lvgl_system *ui, bool enabled,
    uint16_t idle_fallback_milliseconds);

/// @brief Process drawing, timers and touch events once.
/// @details Call often from one task. The API does not start a hidden task. A graphics failure is returned so the
/// application can stop safely.
/// @param ui Initialised graphics object.
/// @param next_delay_milliseconds Optional next polling delay, clamped to 1-20 milliseconds.
esp_err_t kct_lvgl_system_process(kct_lvgl_system *ui, uint32_t *next_delay_milliseconds);

/// @brief Process LVGL once and return a relative delay of up to 1000 milliseconds without touch.
/// @details Touch displays retain the polling cap of 20 milliseconds. Call only from the LVGL owner. Use the event API
/// to wait for the suggested delay or an external notification.
esp_err_t kct_lvgl_system_process_with_extended_delay(kct_lvgl_system *ui, uint32_t *next_delay_milliseconds);

/// @brief Process timers and defer collection of the final asynchronous serial flush.
/// @details Earlier flushes and synchronous fallback can still block. If the previous final flush is pending, poll it
/// once and return a retry delay of 1 millisecond without running LVGL timers. Otherwise the next delay follows the
/// extended-delay processing policy. The final buffer stays owned by LVGL until completion is collected by a process
/// call, complete_flush(), or deinitialisation. Call from the owner only. Do not access draw buffers or independently
/// operate the display while deferred. Errors surface when collecting.
esp_err_t kct_lvgl_system_process_with_deferred_flush(kct_lvgl_system *ui, uint32_t *next_delay_milliseconds);

/// @brief Collect a deferred final flush and report its result. May block until DMA completes.
esp_err_t kct_lvgl_system_complete_flush(kct_lvgl_system *ui);

/// @brief Remove LVGL input and display before releasing the hardware.
esp_err_t kct_lvgl_system_deinitialize(kct_lvgl_system *ui);

/// @brief Create a centred button with a short text label.
/// @return An LVGL button, or NULL if the graphics system is not ready.
/// @note The returned object belongs to LVGL. Do not free it directly.
lv_obj_t *kct_lvgl_system_create_button(kct_lvgl_system *ui, const char *label, uint16_t width, uint16_t height);

/// @brief Change a button's background to an ordinary RGB colour.
/// @param button A button returned by LVGL or kct_lvgl_system_create_button.
/// @param rgb Colour as 0xRRGGBB, not the display's RGB565 format.
esp_err_t kct_lvgl_system_set_button_colour(lv_obj_t *button, uint32_t rgb);

// End of file.
