///
/// @file gpio.h
///
/// @brief Host-only GPIO types and operations.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

// Test fixture only. Do not include this header in firmware builds.

#pragma once

#include "esp_err.h"

typedef int gpio_num_t;

enum {
    GPIO_NUM_NC = -1,
    GPIO_NUM_MAX = 64,
    GPIO_MODE_OUTPUT = 1
};

esp_err_t gpio_set_level(gpio_num_t pin, unsigned level);
esp_err_t gpio_reset_pin(gpio_num_t pin);
esp_err_t gpio_set_direction(gpio_num_t pin, int mode);

// End of file.
