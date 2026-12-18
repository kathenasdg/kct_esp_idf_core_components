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

esp_err_t kct_motor_gpio_set_microstep(kct_motor_driver_model model, unsigned resolution,
    gpio_num_t first, gpio_num_t second, gpio_num_t third)
{
    static const uint8_t a4988[] = {0u, 1u, 2u, 3u, 7u};
    static const uint8_t drv8825[] = {0u, 1u, 2u, 3u, 4u, 5u};

    if(resolution >= sizeof(drv8825) ||
        (model != KCT_MOTOR_DRIVER_A4988 && model != KCT_MOTOR_DRIVER_DRV8825))
    {
        return ESP_ERR_INVALID_ARG;
    }

    if(model == KCT_MOTOR_DRIVER_A4988 && resolution >= sizeof(a4988))
    {
        return ESP_ERR_NOT_SUPPORTED;
    }

    const uint8_t mask = model == KCT_MOTOR_DRIVER_A4988 ?
        a4988[resolution] : drv8825[resolution];
    const gpio_num_t pins[] = {first, second, third};
    for(size_t index = 0u; index < sizeof(pins) / sizeof(pins[0]); index++)
    {
        esp_err_t result = gpio_set_level(pins[index], (mask >> index) & 1u);
        if(result != ESP_OK)
        {
            return result;
        }
    }

    return ESP_OK;
}

// End of file.
