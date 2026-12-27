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

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

typedef int gpio_num_t;

enum
{
    GPIO_NUM_NC = -1,
    GPIO_NUM_MAX = 64,
    GPIO_MODE_OUTPUT = 1,
    GPIO_MODE_INPUT = 2,
    GPIO_PULLUP_ONLY = 3
};

// Host fixture models a contiguous range of output-capable pins.
static inline bool GPIO_IS_VALID_OUTPUT_GPIO(gpio_num_t pin)
{
    return pin >= 0 && pin < GPIO_NUM_MAX;
}

enum
{
    GPIO_PULLUP_DISABLE = 0,
    GPIO_PULLDOWN_DISABLE = 0,
    GPIO_INTR_DISABLE = 0
};

typedef struct
{
    uint64_t pin_bit_mask;
    int mode;
    int pull_up_en;
    int pull_down_en;
    int intr_type;
} gpio_config_t;

esp_err_t gpio_config(const gpio_config_t *configuration);

esp_err_t gpio_set_level(gpio_num_t pin, unsigned level);

esp_err_t gpio_reset_pin(gpio_num_t pin);

esp_err_t gpio_set_direction(gpio_num_t pin, int mode);

esp_err_t gpio_set_pull_mode(gpio_num_t pin, int mode);

int gpio_get_level(gpio_num_t pin);

// End of file.
