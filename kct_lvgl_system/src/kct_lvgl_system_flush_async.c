///
/// @file kct_lvgl_system_flush_async.c
///
/// @brief Asynchronous serial display flush implementation.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

#include "esp_heap_caps.h"

#include "kct_cpu_memory.h"
#include "kct_resource_configuration.h"
#include "kct_task_configuration.h"
#include "kct_lvgl_system_flush_internal.h"

// Single active LVGL instance: compile the worker out of ordinary builds.
typedef struct
{
    kct_display_with_mcu_devices *display;
    const uint16_t *pixels;
    uint16_t x1, y1, x2, y2;
    size_t count;
} kct_lvgl_system_flush_job;

struct kct_lvgl_flush_state
{
    QueueHandle_t queue;
    SemaphoreHandle_t complete;
    uint8_t *second_buffer;
    esp_err_t result;
    bool pending;
    bool native;
    kct_display_with_mcu_devices_transfer transfer;
    uint8_t *native_pixels;
    size_t native_bytes;
};

/// @brief Worker touches hardware only; LVGL remains owned by its task.
static void kct_lvgl_system_flush_worker(void *argument)
{
    kct_lvgl_system *ui = argument;
    kct_lvgl_system_flush_job job;
    while(xQueueReceive(ui->flush->queue, &job, portMAX_DELAY) == pdTRUE)
    {
        if(job.pixels == NULL)
        {
            break;
        }

        ui->flush->result = kct_display_with_mcu_devices_draw_rgb565(job.display, job.x1, job.y1, job.x2,
            job.y2, job.pixels, job.count);
        xSemaphoreGive(ui->flush->complete);
    }
    xSemaphoreGive(ui->flush->complete);
    vTaskDelete(NULL);
}

/// @brief Convert RGB565 between native little endian and panel byte order.
static void kct_lvgl_system_swap_pixels(uint8_t *pixels, size_t bytes)
{
    size_t byte_offset = 0u;
    // Fixed-size memcpy permits word operations without alignment or aliasing assumptions.
    for(; bytes - byte_offset >= sizeof(uint32_t); byte_offset += sizeof(uint32_t))
    {
        uint32_t word;
        memcpy(&word, pixels + byte_offset, sizeof(word));
        word = ((word & UINT32_C(0x00ff00ff)) << 8u) | ((word & UINT32_C(0xff00ff00)) >> 8u);
        memcpy(pixels + byte_offset, &word, sizeof(word));
    }

    if(bytes - byte_offset >= 2u)
    {
        const uint8_t first = pixels[byte_offset];
        pixels[byte_offset] = pixels[byte_offset + 1u];
        pixels[byte_offset + 1u] = first;
    }
}

/// @brief Collect a completed flush without releasing a buffer still borrowed by the driver.
static bool kct_lvgl_system_collect_flush(lv_display_t *display, bool blocking)
{
    kct_lvgl_system *ui = lv_display_get_driver_data(display);
    if(ui == NULL || ui->flush == NULL || !ui->flush->pending)
    {
        return true;
    }

    if(ui->flush->native)
    {
        // LVGL's wait callback cannot return an error or leave its buffer borrowed. Never release memory on a failed
        // collection. Yield and retry, even on teardown.
        esp_err_t result;
        do
        {
            result = kct_display_with_mcu_devices_transfer_wait(ui->display,
                blocking ? portMAX_DELAY : 0u);
            if(result != ESP_OK)
            {
                // A zero-tick timeout is an ordinary pending transfer, not a display error.
                if(!blocking && result == ESP_ERR_TIMEOUT)
                {
                    return false;
                }

                if(ui->last_error == ESP_OK)
                {
                    ui->last_error = result;
                }

                if(!blocking)
                {
                    return false;
                }

                vTaskDelay(1u);
            }
        } while(result != ESP_OK);
        kct_lvgl_system_swap_pixels(ui->flush->native_pixels, ui->flush->native_bytes);
        ui->flush->native_pixels = NULL;
        ui->flush->native_bytes = 0u;
        ui->flush->result = ESP_OK;
    }
    else
    {
        while(xSemaphoreTake(ui->flush->complete, blocking ? portMAX_DELAY : 0u) != pdTRUE)
        {
            if(!blocking)
            {
                return false;
            }
        }
    }
    ui->flush->pending = false;

    if(ui->last_error == ESP_OK)
    {
        ui->last_error = ui->flush->result;
    }

    lv_display_flush_ready(display);

    return true;
}

/// @brief Join the outstanding flush before LVGL reuses its source buffer.
void kct_lvgl_system_wait_for_flush(lv_display_t *display)
{
    (void)kct_lvgl_system_collect_flush(display, true);
}

bool kct_lvgl_system_poll_flush(lv_display_t *display)
{
    return kct_lvgl_system_collect_flush(display, false);
}

/// @brief Prefer two small DMA-capable LVGL buffers without a flush worker.
static bool kct_lvgl_system_start_native_flush(kct_lvgl_system *ui)
{
    if(!KCT_DISPLAY_NATIVE_ASYNC || ui->display->qspi_device == NULL)
    {
        return false;
    }

    const size_t row_bytes = (size_t)ui->display->active_width_pixels * 2u;
    const size_t limit = KCT_DISPLAY_NATIVE_TRANSFER_BYTES;
    size_t bytes = ui->draw_buffer_bytes < limit ? ui->draw_buffer_bytes : limit;
    bytes -= bytes % row_bytes;
    if(bytes == 0u ||
        lv_draw_buf_width_to_stride(ui->display->active_width_pixels, LV_COLOR_FORMAT_RGB565) != row_bytes)
    {
        return false;
    }

    const unsigned int caps = MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    uint8_t *first = heap_caps_malloc(bytes, caps);
    uint8_t *second = heap_caps_malloc(bytes, caps);
    if(first == NULL || second == NULL || ((uintptr_t)first & 3u) != 0u || ((uintptr_t)second & 3u) != 0u ||
        lv_draw_buf_align(first, LV_COLOR_FORMAT_RGB565) != first ||
        lv_draw_buf_align(second, LV_COLOR_FORMAT_RGB565) != second)
    {
        if(first != NULL)
        {
            heap_caps_free(first);
        }

        if(second != NULL)
        {
            heap_caps_free(second);
        }

        return false;
    }
    uint8_t *old = ui->draw_buffer;
    ui->draw_buffer = first;
    ui->draw_buffer_bytes = bytes;
    ui->flush->second_buffer = second;
    ui->flush->native = true;
    lv_display_set_buffers(ui->lvgl_display, first, second, bytes, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_wait_cb(ui->lvgl_display, kct_lvgl_system_wait_for_flush);
    heap_caps_free(old);

    return true;
}

/// @brief Prefer native DMA, then a worker, then one synchronous buffer.
void kct_lvgl_system_start_flush_worker(kct_lvgl_system *ui)
{
    if(ui->display->configuration.bus != KCT_DISPLAY_WITH_MCU_DEVICES_BUS_QSPI &&
        ui->display->configuration.bus != KCT_DISPLAY_WITH_MCU_DEVICES_BUS_HARDWARE_SPI)
    {
        return;
    }

    ui->flush = heap_caps_calloc(1u, sizeof(*ui->flush), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if(ui->flush == NULL)
    {
        return;
    }

    if(kct_lvgl_system_start_native_flush(ui))
    {
        return;
    }

    ui->flush->second_buffer =
        kct_cpu_memory_allocate(1u, ui->draw_buffer_bytes, !KCT_LVGL_INTERNAL_FIRST, false);
    if(ui->flush->second_buffer == NULL)
    {
        kct_lvgl_system_release_flush_buffer(ui);
        return;
    }

    ui->flush->queue = xQueueCreate(1u, sizeof(kct_lvgl_system_flush_job));
    ui->flush->complete = xSemaphoreCreateBinary();
    if(ui->flush->queue == NULL || ui->flush->complete == NULL ||
        xTaskCreatePinnedToCore(kct_lvgl_system_flush_worker, "kct_lvgl_flush", 4096u, ui, 5u, NULL,
            kct_task_configuration_resolve_core(KCT_LVGL_FLUSH_TASK_CORE)) != pdPASS)
    {
        if(ui->flush->queue != NULL)
        {
            vQueueDelete(ui->flush->queue);
        }

        if(ui->flush->complete != NULL)
        {
            vSemaphoreDelete(ui->flush->complete);
        }
        kct_lvgl_system_release_flush_buffer(ui);

        return;
    }

    lv_display_set_buffers(ui->lvgl_display, ui->draw_buffer, ui->flush->second_buffer,
        ui->draw_buffer_bytes, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_wait_cb(ui->lvgl_display, kct_lvgl_system_wait_for_flush);
}

/// @brief Drain native DMA or join the worker before deleting LVGL or its buffers.
void kct_lvgl_system_stop_flush_worker(kct_lvgl_system *ui)
{
    if(ui->flush == NULL)
    {
        return;
    }

    if(ui->flush->native)
    {
        kct_lvgl_system_wait_for_flush(ui->lvgl_display);

        return;
    }

    if(ui->flush->queue == NULL)
    {
        return;
    }

    kct_lvgl_system_wait_for_flush(ui->lvgl_display);
    const kct_lvgl_system_flush_job stop = {0};
    (void)xQueueSend(ui->flush->queue, &stop, portMAX_DELAY);
    (void)xSemaphoreTake(ui->flush->complete, portMAX_DELAY);
    vQueueDelete(ui->flush->queue);
    vSemaphoreDelete(ui->flush->complete);
    // LVGL's display object must be deleted before freeing its draw memory. release_lvgl_objects frees the second
    // buffer after deleting display.
    ui->flush->queue = NULL;
    ui->flush->complete = NULL;
}

void kct_lvgl_system_release_flush_buffer(kct_lvgl_system *ui)
{
    if(ui->flush != NULL)
    {
        heap_caps_free(ui->flush->second_buffer);
        heap_caps_free(ui->flush);
        ui->flush = NULL;
    }
}

bool kct_lvgl_system_submit_flush(kct_lvgl_system *ui, const lv_area_t *area, const uint16_t *pixels, size_t width,
    size_t height)
{
    if(ui->flush == NULL)
    {
        return false;
    }

    if(ui->flush->native)
    {
        // Only mutate the two LVGL-owned partial draw buffers, never external memory.
        if(pixels != (const uint16_t *)ui->draw_buffer &&
            pixels != (const uint16_t *)ui->flush->second_buffer)
        {
            return false;
        }

        if(height > ui->draw_buffer_bytes / 2u / width)
        {
            return false;
        }

        const size_t bytes = width * height * 2u;
        if((bytes & 3u) != 0u || lv_draw_buf_width_to_stride(width, LV_COLOR_FORMAT_RGB565) != width * 2u)
        {
            return false;
        }

        uint8_t *wire_pixels = (uint8_t *)pixels;
        kct_lvgl_system_swap_pixels(wire_pixels, bytes);

        esp_err_t result =
            kct_display_with_mcu_devices_transfer_submit(ui->display, (uint16_t)area->x1, (uint16_t)area->y1,
                (uint16_t)area->x2, (uint16_t)area->y2, wire_pixels, bytes, &ui->flush->transfer);
        if(result == ESP_OK)
        {
            ui->flush->native_pixels = wire_pixels;
            ui->flush->native_bytes = bytes;
            ui->flush->pending = true;

            return true;
        }

        kct_lvgl_system_swap_pixels(wire_pixels, bytes);
        // Admission failure leaves no queued transfer. Use the ordinary drawing path for unsupported buffers or
        // transient queue pressure; report other errors.
        if(result == ESP_ERR_INVALID_ARG || result == ESP_ERR_INVALID_SIZE || result == ESP_ERR_NOT_SUPPORTED ||
            result == ESP_ERR_TIMEOUT)
        {
            return false;
        }

        ui->last_error = result;
        lv_display_flush_ready(ui->lvgl_display);

        return true;
    }

    if(ui->flush->queue != NULL)
    {
        const kct_lvgl_system_flush_job job =
        {
            .display = ui->display, .pixels = pixels,
            .x1 = (uint16_t)area->x1, .y1 = (uint16_t)area->y1,
            .x2 = (uint16_t)area->x2, .y2 = (uint16_t)area->y2,
            .count = width * height
        };

        if(xQueueSend(ui->flush->queue, &job, portMAX_DELAY) == pdTRUE)
        {
            ui->flush->pending = true;
            return true;
        }

        ui->last_error = ESP_FAIL;
        lv_display_flush_ready(ui->lvgl_display);

        return true;
    }

    return false;
}

// End of file.
