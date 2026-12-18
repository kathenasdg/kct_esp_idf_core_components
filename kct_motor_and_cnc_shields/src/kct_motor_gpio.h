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
#include "kct_motor_driver_model.h"

bool kct_motor_gpio_is_valid_or_unassigned(gpio_num_t pin);

esp_err_t kct_motor_gpio_add_unique(gpio_num_t pin, gpio_num_t *pins, size_t *count,
    size_t capacity);

esp_err_t kct_motor_gpio_configure_output(gpio_num_t pin);

/// @brief Set three microstep outputs using the shared A4988/DRV8825 truth table.
/// @param resolution Index from full step (0) to 1/32 step (5).
esp_err_t kct_motor_gpio_set_microstep(kct_motor_driver_model model, unsigned resolution,
    gpio_num_t first, gpio_num_t second, gpio_num_t third);

// End of file.
