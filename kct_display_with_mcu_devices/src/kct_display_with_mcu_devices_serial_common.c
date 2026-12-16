///
/// @file kct_display_with_mcu_devices_serial_common.c
///
/// @brief Shared hardware SPI and QSPI transfer and pin handling.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <string.h>

#include "esp_memory_utils.h"
#include "kct_resource_configuration.h"
#include "kct_display_with_mcu_devices_serial_common.h"

/// @brief Pack native RGB565 into big-endian panel bytes in pixel pairs.
/// @details A pair is assembled once as a 32-bit value and written with memcpy to preserve strict
/// aliasing and alignment on all ESP32 targets. The final odd pixel is handled independently for
/// short transfers.
void kct_display_with_mcu_devices_serial_common_convert_rgb565(uint8_t *destination,
    const uint16_t *source, size_t pixel_count)
{
    size_t index = 0u;
    for(; index + 1u < pixel_count; index += 2u)
    {
        const uint32_t packed = ((uint32_t)source[index] << 16u) | (uint32_t)source[index + 1u];
        // ESP32 uses little-endian byte order; keep native tests portable.
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        const uint32_t panel_order = __builtin_bswap32(packed);
#else
        const uint32_t panel_order = packed;
#endif
        memcpy(destination + index * 2u, &panel_order, sizeof(panel_order));
    }

    if(index < pixel_count)
    {
        destination[index * 2u] = (uint8_t)(source[index] >> 8u);
        destination[index * 2u + 1u] = (uint8_t)source[index];
    }
}

/// @brief Initialise only the RGB565 bytes that will be transmitted.
void kct_display_with_mcu_devices_serial_common_fill_rgb565(uint8_t *destination,
    size_t pixel_count, uint16_t colour)
{
    if(pixel_count == 0u)
    {
        return;
    }

    // Seed one wire-order pixel and duplicate the already filled span. Each copy has
    // disjoint source and destination ranges, including the final partial copy.
    const size_t length = pixel_count * 2u;
    destination[0] = (uint8_t)(colour >> 8u);
    destination[1] = (uint8_t)colour;
    for(size_t filled = 2u; filled < length;)
    {
        const size_t remaining = length - filled;
        const size_t copy = remaining < filled ? remaining : filled;
        memcpy(destination + filled, destination, copy);
        filled += copy;
    }
}

esp_err_t kct_display_with_mcu_devices_serial_common_async_validate(kct_display_with_mcu_devices *display,
    const uint8_t *wire_pixels, size_t wire_bytes)
{
    if(!KCT_DISPLAY_NATIVE_ASYNC)
    {
        return ESP_ERR_NOT_SUPPORTED;
    }

    if(display->qspi_device == NULL)
    {
        return ESP_ERR_INVALID_STATE;
    }

    if(wire_bytes == 0u || wire_bytes > KCT_DISPLAY_NATIVE_TRANSFER_BYTES ||
        (wire_bytes & 3u) != 0u)
    {
        return ESP_ERR_INVALID_SIZE;
    }

    if(wire_pixels == NULL || ((uintptr_t)wire_pixels & 3u) != 0u ||
        !esp_ptr_dma_capable(wire_pixels) || !esp_ptr_dma_capable(wire_pixels + wire_bytes - 1u))
    {
        return ESP_ERR_INVALID_ARG;
    }

    return ESP_OK;
}

esp_err_t kct_display_with_mcu_devices_serial_common_async_wait(kct_display_with_mcu_devices *display,
    TickType_t timeout_ticks)
{
    spi_transaction_t *finished = NULL;
    esp_err_t result = spi_device_get_trans_result(display->qspi_device, &finished, timeout_ticks);
    if(result != ESP_OK)
    {
        return result;
    }

    if(finished != &display->async_transfer->transaction.base)
    {
        return ESP_ERR_INVALID_STATE;
    }
    display->async_transfer->transaction = (spi_transaction_ext_t){0};
    display->async_transfer = NULL;

    return ESP_OK;
}

esp_err_t kct_display_with_mcu_devices_serial_common_async_queue(kct_display_with_mcu_devices *display,
    kct_display_with_mcu_devices_transfer *transfer)
{
    esp_err_t result = spi_device_queue_trans(display->qspi_device, &transfer->transaction.base, 0u);
    if(result == ESP_OK)
    {
        display->async_transfer = transfer;
    }
    else
    {
        transfer->transaction = (spi_transaction_ext_t){0};
    }

    return result;
}

esp_err_t kct_display_with_mcu_devices_serial_common_initialize_pins(kct_display_with_mcu_devices *display)
{
    esp_err_t operation_result;
    if(display->configuration.reset_gpio_number != GPIO_NUM_NC)
    {
        operation_result = gpio_set_direction(display->configuration.reset_gpio_number,
            GPIO_MODE_OUTPUT);
        if(operation_result != ESP_OK)
        {
            return operation_result;
        }

        operation_result = gpio_set_level(display->configuration.reset_gpio_number, 1);
        if(operation_result != ESP_OK)
        {
            return operation_result;
        }
    }

    if(display->configuration.backlight_gpio_configured)
    {
        operation_result = gpio_set_direction(display->configuration.backlight_gpio_number,
            GPIO_MODE_OUTPUT);
        if(operation_result != ESP_OK)
        {
            return operation_result;
        }

        // Startup leaves the backlight inactive until explicitly enabled.
        operation_result = gpio_set_level(display->configuration.backlight_gpio_number,
            1u - display->configuration.backlight_active_level);
        if(operation_result != ESP_OK)
        {
            return operation_result;
        }
    }

    return ESP_OK;
}

// End of file.
