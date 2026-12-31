///
/// @file kct_device_configuration_gpio_rules.h
///
/// @brief Shared range rules for YAML-declared GPIOs, independent of ESP-IDF.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <string.h>

/// @brief Validate an optional pin, including the unavailable ESP32-S3 pads.
static inline bool kct_device_configuration_pin_is_valid(int gpio_number, const char *chip, bool output_required)
{
    if(gpio_number == -1)
    {
        return true;
    }

    if(gpio_number < 0 || gpio_number > 63)
    {
        return false;
    }

    if(chip != NULL && strcmp(chip, "ESP32-S3") == 0)
    {
        if(gpio_number > 48 || (gpio_number >= 22 && gpio_number <= 25))
        {
            return false;
        }

        // ESP32-S3 GPIO46 has no output capability. GPIO45 is a strapping pin; its electrical suitability must still be
        // checked for each board.
        if(output_required && gpio_number == 46)
        {
            return false;
        }
    }

    return true;
}

// End of file.
