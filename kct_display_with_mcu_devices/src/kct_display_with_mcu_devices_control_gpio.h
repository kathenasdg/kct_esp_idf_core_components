///
/// @file kct_display_with_mcu_devices_control_gpio.h
///
/// @brief Private reset and backlight setup for serial displays.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include "kct_display_with_mcu_devices.h"

/// @brief Release optional reset and leave the backlight inactive before panel startup.
esp_err_t kct_display_with_mcu_devices_initialize_control_pins(
    const kct_display_with_mcu_devices_configuration *configuration);

// End of file.
