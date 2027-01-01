///
/// @file kct_display_with_mcu_devices_control_gpio.c
///
/// @brief Private reset and backlight setup for serial displays.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_display_with_mcu_devices_control_gpio.h"

/// @brief Set the initial level only after the pin has been configured as an output.
static esp_err_t kct_display_with_mcu_devices_initialize_output(gpio_num_t pin, unsigned level)
{
    esp_err_t result = gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    return result == ESP_OK ? gpio_set_level(pin, level) : result;
}

/// @brief Configure the optional panel controls in order and return the first GPIO error.
esp_err_t kct_display_with_mcu_devices_initialize_control_pins(
    const kct_display_with_mcu_devices_configuration *configuration)
{
    esp_err_t result = ESP_OK;
    if(configuration->reset_gpio_number != GPIO_NUM_NC)
    {
        result = kct_display_with_mcu_devices_initialize_output(configuration->reset_gpio_number, 1u);
    }

    if(result == ESP_OK && configuration->backlight_gpio_configured)
    {
        result = kct_display_with_mcu_devices_initialize_output(configuration->backlight_gpio_number,
            configuration->backlight_active_level == 0u ? 1u : 0u);
    }
    return result;
}

// End of file.
