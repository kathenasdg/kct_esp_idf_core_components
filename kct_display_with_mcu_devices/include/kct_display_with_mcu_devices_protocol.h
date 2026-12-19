///
/// @file kct_display_with_mcu_devices_protocol.h
///
/// @brief Private display bus dispatch and shared transport lifecycle.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include "kct_display_with_mcu_devices.h"
#include "kct_display_with_mcu_devices_rgb.h"

/// @brief Check transport GPIO ranges, reserved pins and duplicates.
bool kct_display_with_mcu_devices_protocol_pins_are_valid(
    const kct_display_with_mcu_devices_configuration *configuration);

/// @brief Initialise the selected transport without running chip commands.
esp_err_t kct_display_with_mcu_devices_protocol_initialize(kct_display_with_mcu_devices *display);

/// @brief Release resources owned by the selected transport.
esp_err_t kct_display_with_mcu_devices_protocol_deinitialize(kct_display_with_mcu_devices *display);

/// @brief Send a chip command and its optional borrowed data payload.
esp_err_t kct_display_with_mcu_devices_protocol_write_command(kct_display_with_mcu_devices *display,
    uint8_t command, const uint8_t *data_bytes, size_t data_size);

/// @brief Write data after the previously selected serial command.
esp_err_t kct_display_with_mcu_devices_protocol_write_data(kct_display_with_mcu_devices *display,
    const uint8_t *data_bytes, size_t data_size);

/// @brief Write repeated RGB565 pixels through the serial protocol.
esp_err_t kct_display_with_mcu_devices_protocol_fill_pixels(kct_display_with_mcu_devices *display,
    uint16_t pixel_colour, uint32_t pixel_count);

/// @brief Wait for panel settling using scheduler ticks where possible.
void kct_display_with_mcu_devices_protocol_delay(uint32_t delay_milliseconds);

// End of file.
