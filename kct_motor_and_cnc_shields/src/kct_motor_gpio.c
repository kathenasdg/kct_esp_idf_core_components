///
/// @file kct_motor_gpio.c
///
/// @brief Shared motor GPIO checks and optional output setup.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_motor_gpio.h"

bool kct_motor_gpio_is_valid_or_unassigned(gpio_num_t pin)
{
    return pin == GPIO_NUM_NC || (pin >= 0 && pin < GPIO_NUM_MAX);
}

/// @brief Reject invalid or duplicate required pins before recording them.
esp_err_t kct_motor_gpio_add_unique(gpio_num_t pin, gpio_num_t *pins, size_t *count,
    size_t capacity)
{
    if(pin < 0 || pin >= GPIO_NUM_MAX || count == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    for(size_t index = 0u; index < *count; ++index)
    {
        if(pins[index] == pin)
        {
            return ESP_ERR_INVALID_ARG;
        }
    }

    if(*count >= capacity)
    {
        return ESP_ERR_INVALID_SIZE;
    }

    pins[(*count)++] = pin;
    return ESP_OK;
}

/// @brief Configure an assigned pin; leave unassigned pins alone.
esp_err_t kct_motor_gpio_configure_output(gpio_num_t pin)
{
    if(pin < 0)
    {
        return ESP_OK;
    }

    return gpio_set_direction(pin, GPIO_MODE_OUTPUT);
}

// End of file.
