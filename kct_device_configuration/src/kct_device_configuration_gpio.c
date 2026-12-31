///
/// @file kct_device_configuration_gpio.c
///
/// @brief Shared range rules for YAML-declared GPIOs, independent of ESP-IDF.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_device_configuration_gpio.h"
#include "kct_device_configuration_gpio_rules.h"

/// @brief Validate an optional pin, including the unavailable ESP32-S3 pads.
bool kct_device_configuration_gpio_is_valid_for_chip(gpio_num_t gpio_number, const char *chip, bool output_required)
{
    return kct_device_configuration_pin_is_valid(gpio_number, chip, output_required);
}

// End of file.
