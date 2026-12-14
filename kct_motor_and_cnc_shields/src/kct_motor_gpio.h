///
/// @file kct_motor_gpio.h
///
/// @brief Private GPIO helpers for the motor driver and CNC shield.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include "driver/gpio.h"
#include "esp_err.h"

bool kct_motor_gpio_is_valid_or_unassigned(gpio_num_t pin);

esp_err_t kct_motor_gpio_add_unique(gpio_num_t pin, gpio_num_t *pins, size_t *count,
    size_t capacity);

esp_err_t kct_motor_gpio_configure_output(gpio_num_t pin);

// End of file.
