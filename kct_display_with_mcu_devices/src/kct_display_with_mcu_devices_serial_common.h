///
/// @file kct_display_with_mcu_devices_serial_common.h
///
/// @brief Private helpers for hardware SPI and QSPI displays.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include "kct_display_with_mcu_devices.h"

// Destination must have room for pixel_count * 2 bytes; conversion requires non-overlapping
// source and destination. Both helpers write panel-order bytes, including odd pixel counts.
void kct_display_with_mcu_devices_serial_common_convert_rgb565(uint8_t *destination,
    const uint16_t *source, size_t pixel_count);

void kct_display_with_mcu_devices_serial_common_fill_rgb565(uint8_t *destination,
    size_t pixel_count, uint16_t colour);

// Call with the same display lock as the transport entry point.
esp_err_t kct_display_with_mcu_devices_serial_common_async_validate(kct_display_with_mcu_devices *display,
    const uint8_t *wire_pixels, size_t wire_bytes);

esp_err_t kct_display_with_mcu_devices_serial_common_async_wait(kct_display_with_mcu_devices *display,
    TickType_t timeout_ticks);

esp_err_t kct_display_with_mcu_devices_serial_common_async_queue(kct_display_with_mcu_devices *display,
    kct_display_with_mcu_devices_transfer *transfer);

esp_err_t kct_display_with_mcu_devices_serial_common_initialize_pins(kct_display_with_mcu_devices *display);

/// @brief Register the selected hardware SPI host and device, retaining ownership on failure.
esp_err_t kct_display_with_mcu_devices_serial_common_open_bus(
    kct_display_with_mcu_devices *display, bool quad);

/// @brief Remove the device before freeing its bus, retaining failed resources for retry.
esp_err_t kct_display_with_mcu_devices_serial_common_close_bus(kct_display_with_mcu_devices *display);

/// @brief Drive the optional backlight inactive without resetting its GPIO.
esp_err_t kct_display_with_mcu_devices_serial_common_disable_backlight(
    kct_display_with_mcu_devices *display);

// End of file.
