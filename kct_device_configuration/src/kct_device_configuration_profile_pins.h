///
/// @file kct_device_configuration_profile_pins.h
///
/// @brief Private shared pin lists for profile validation and ownership checks.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include "kct_device_configuration.h"
#include "kct_device_configuration_gpio.h"

typedef struct
{
    gpio_num_t values[8];
    size_t count;
} kct_device_configuration_profile_pin_list;

static inline kct_device_configuration_profile_pin_list kct_device_configuration_profile_audio_pins(
    const kct_device_configuration_audio_configuration *audio)
{
    return (kct_device_configuration_profile_pin_list)
    {
        .values =
        {
            audio->bit_clock_gpio_number, audio->word_select_gpio_number,
            audio->data_out_gpio_number, audio->data_in_gpio_number,
            audio->master_clock_gpio_number, audio->amplifier_enable_gpio_number
        },
        .count = 6u
    };
}

static inline kct_device_configuration_profile_pin_list kct_device_configuration_profile_touch_pins(
    const kct_device_configuration_profile *profile)
{
    return (kct_device_configuration_profile_pin_list)
    {
        .values =
        {
            profile->touch_i2c_data_gpio_number, profile->touch_i2c_clock_gpio_number,
            profile->touch_reset_gpio_number, profile->touch_interrupt_gpio_number
        },
        .count = 4u
    };
}

/// @brief Required active serial bus pins followed by optional reset and backlight.
static inline kct_device_configuration_profile_pin_list kct_device_configuration_profile_screen_pins(
    const kct_device_configuration_profile *profile, bool quad)
{
    kct_device_configuration_profile_pin_list list =
    {
        .values =
        {
            profile->display_chip_select_gpio_number, profile->display_clock_gpio_number,
            profile->display_data_out_gpio_number,
            quad ? profile->display_data_in_gpio_number : profile->display_data_command_gpio_number
        },
        .count = 4u
    };

    if(quad)
    {
        list.values[list.count++] = profile->display_qspi_data2_gpio_number;
        list.values[list.count++] = profile->display_qspi_data3_gpio_number;
    }

    list.values[list.count++] = profile->display_reset_gpio_number;
    list.values[list.count++] = profile->display_backlight_gpio_number;

    return list;
}

/// @brief Accept only SPI controllers available for an enabled SD slot.
static inline bool kct_device_configuration_sd_host_is_valid(kct_mcu_development_devices_sd_card_spi_host host)
{
    return host == KCT_MCU_DEVELOPMENT_DEVICES_SD_CARD_SPI_HOST_SPI2 ||
        host == KCT_MCU_DEVELOPMENT_DEVICES_SD_CARD_SPI_HOST_SPI3;
}

/// @brief Check the range and completeness of a fixed signal group before assigning ownership.
/// @details An unused group must have no pins. An enabled group requires every pin.
static inline kct_device_configuration_validation_status kct_device_configuration_validate_fixed_group(
    const gpio_num_t *pins, size_t count, const char *chip, bool enabled)
{
    for(size_t i = 0; i < count; ++i)
    {
        if(!kct_device_configuration_gpio_is_valid_for_chip(pins[i], chip, false))
        {
            return KCT_DEVICE_CONFIGURATION_INVALID_GPIO;
        }
        if((pins[i] != GPIO_NUM_NC) != enabled)
        {
            return KCT_DEVICE_CONFIGURATION_INCOMPLETE;
        }
    }
    return KCT_DEVICE_CONFIGURATION_VALID;
}

// End of file.
