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

// Call with the same display lock as the transport entry point.
esp_err_t kct_display_with_mcu_devices_serial_common_async_validate(kct_display_with_mcu_devices *display,
    const uint8_t *wire_pixels, size_t wire_bytes);

esp_err_t kct_display_with_mcu_devices_serial_common_async_wait(kct_display_with_mcu_devices *display,
    TickType_t timeout_ticks);

esp_err_t kct_display_with_mcu_devices_serial_common_async_queue(kct_display_with_mcu_devices *display,
    kct_display_with_mcu_devices_transfer *transfer);

esp_err_t kct_display_with_mcu_devices_serial_common_initialize_pins(kct_display_with_mcu_devices *display);

// End of file.
