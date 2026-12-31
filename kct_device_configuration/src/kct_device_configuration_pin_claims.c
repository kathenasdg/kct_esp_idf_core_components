///
/// @file kct_device_configuration_pin_claims.c
///
/// @brief Check live peripheral pin plans before starting hardware.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <stddef.h>
#include <string.h>

#include "kct_device_configuration.h"
#include "kct_device_configuration_profile_pins.h"

/// @brief Share only the same signal of an I2C bus.
static bool kct_device_configuration_pin_claims_can_share(kct_device_configuration_pin_role first,
    kct_device_configuration_pin_role second)
{
    return first == second && first != KCT_DEVICE_CONFIGURATION_PIN_EXCLUSIVE;
}

kct_device_configuration_validation_status kct_device_configuration_check_gpio_claims(
    const kct_device_configuration_pin_claim *claims, size_t count, kct_device_configuration_pin_conflict *conflict)
{
    if(conflict != NULL)
    {
        *conflict = (kct_device_configuration_pin_conflict){0};
        conflict->gpio = GPIO_NUM_NC;
    }

    if(count > 0u && claims == NULL)
    {
        return KCT_DEVICE_CONFIGURATION_INVALID_ARGUMENT;
    }

    for(size_t first = 0u; first < count; first++)
    {
        if(claims[first].gpio < 0)
        {
            continue;
        }

        if(claims[first].owner == NULL)
        {
            return KCT_DEVICE_CONFIGURATION_INVALID_ARGUMENT;
        }

        for(size_t second = 0u; second < first; second++)
        {
            if(claims[first].gpio != claims[second].gpio ||
                kct_device_configuration_pin_claims_can_share(claims[first].role, claims[second].role))
            {
                continue;
            }

            if(conflict != NULL)
            {
                conflict->gpio = claims[first].gpio;
                conflict->first_owner = claims[second].owner;
                conflict->second_owner = claims[first].owner;
            }

            return KCT_DEVICE_CONFIGURATION_CONFLICTING_GPIO;
        }
    }

    return KCT_DEVICE_CONFIGURATION_VALID;
}

/// @brief Append a pin to a fixed list with no heap allocation.
static bool kct_device_configuration_pin_claims_add(kct_device_configuration_pin_claim *claims, size_t *count,
    gpio_num_t gpio, kct_device_configuration_pin_role role, const char *owner)
{
    if(gpio < 0)
    {
        return true;
    }

    if(*count >= 24u)
    {
        return false;
    }

    claims[*count] = (kct_device_configuration_pin_claim){gpio, role, owner};

    // Increment the counter.
    (*count)++;

    return true;
}

kct_device_configuration_validation_status kct_device_configuration_check_peripheral_pins(
    const kct_device_configuration_active_profiles *profiles, kct_device_configuration_peripherals peripherals,
    kct_device_configuration_pin_conflict *conflict)
{
    if(profiles == NULL || profiles->display == NULL || profiles->mcu_board == NULL)
    {
        return KCT_DEVICE_CONFIGURATION_INVALID_ARGUMENT;
    }

    const kct_device_configuration_profile *display = profiles->display;
    const kct_device_configuration_mcu_development_devices_build_configuration *board = profiles->mcu_board;
    kct_device_configuration_pin_claim claims[24] = {0};
    // The display bus has exclusive control of its clock and data lines.
    const bool quad = display->display_interface != NULL && strcmp(display->display_interface, "QSPI") == 0;
    const kct_device_configuration_profile_pin_list screen =
        kct_device_configuration_profile_screen_pins(display, quad);

    size_t count = 0u;
    size_t index;
    for(index = 0u; index < screen.count; index++)
    {
        if(!kct_device_configuration_gpio_is_valid_for_chip(screen.values[index], board->microcontroller_chip, true))
        {
            return KCT_DEVICE_CONFIGURATION_INVALID_GPIO;
        }
        if(!kct_device_configuration_pin_claims_add(claims, &count, screen.values[index],
                KCT_DEVICE_CONFIGURATION_PIN_EXCLUSIVE, "Display"))
        {
            return KCT_DEVICE_CONFIGURATION_INVALID_ARGUMENT;
        }
    }

    if(display->touch_runtime_supported)
    {
        const kct_device_configuration_profile_pin_list touch = kct_device_configuration_profile_touch_pins(display);
        const char *const names[] = {"Touch I2C data", "Touch I2C clock", "Touch reset", "Touch interrupt"};
        const kct_device_configuration_pin_role roles[] =
        {
            KCT_DEVICE_CONFIGURATION_PIN_I2C_DATA, KCT_DEVICE_CONFIGURATION_PIN_I2C_CLOCK,
            KCT_DEVICE_CONFIGURATION_PIN_EXCLUSIVE, KCT_DEVICE_CONFIGURATION_PIN_EXCLUSIVE
        };

        for(index = 0u; index < touch.count; index++)
        {
            if(!kct_device_configuration_gpio_is_valid_for_chip(touch.values[index], board->microcontroller_chip,
                    index != 3u))
            {
                return KCT_DEVICE_CONFIGURATION_INVALID_GPIO;
            }
            if(!kct_device_configuration_pin_claims_add(claims, &count, touch.values[index], roles[index],
                    names[index]))
            {
                return KCT_DEVICE_CONFIGURATION_INVALID_ARGUMENT;
            }
        }
    }

    const gpio_num_t *fixed = board->fixed_gpio_numbers;
    if(peripherals.sdcard)
    {
        if(board->sd_card_spi_host == KCT_MCU_DEVELOPMENT_DEVICES_SD_CARD_SPI_HOST_NONE)
        {
            return KCT_DEVICE_CONFIGURATION_INCOMPLETE;
        }
        if(board->sd_card_spi_host != KCT_MCU_DEVELOPMENT_DEVICES_SD_CARD_SPI_HOST_SPI2 &&
            board->sd_card_spi_host != KCT_MCU_DEVELOPMENT_DEVICES_SD_CARD_SPI_HOST_SPI3)
        {
            return KCT_DEVICE_CONFIGURATION_PROFILE_CONFLICT;
        }
        const gpio_num_t *sd = &fixed[KCT_MCU_DEVELOPMENT_DEVICES_FIXED_GPIO_SD_CARD_CHIP_SELECT];
        const kct_device_configuration_validation_status status =
            kct_device_configuration_validate_fixed_group(sd, 4u, board->microcontroller_chip, true);
        if(status != KCT_DEVICE_CONFIGURATION_VALID)
        {
            return status;
        }

        const char *names[] =
        {
            "SD card chip select",
            "SD card command",
            "SD card clock",
            "SD card data"
        };

        for(index = 0u; index < 4u; index++)
        {
            if(!kct_device_configuration_pin_claims_add(claims, &count,
                    sd[index],
                    KCT_DEVICE_CONFIGURATION_PIN_EXCLUSIVE, names[index]))
            {
                return KCT_DEVICE_CONFIGURATION_INVALID_ARGUMENT;
            }
        }
    }

    if(peripherals.usb)
    {
        const gpio_num_t *usb = &fixed[KCT_MCU_DEVELOPMENT_DEVICES_FIXED_GPIO_USB_DATA_PLUS];
        const kct_device_configuration_validation_status status =
            kct_device_configuration_validate_fixed_group(usb, 2u, board->microcontroller_chip, true);
        if(status != KCT_DEVICE_CONFIGURATION_VALID)
        {
            return status;
        }

        if(!kct_device_configuration_pin_claims_add(claims, &count,
                usb[0], KCT_DEVICE_CONFIGURATION_PIN_EXCLUSIVE,
                "USB data plus") ||
            !kct_device_configuration_pin_claims_add(claims, &count,
                usb[1], KCT_DEVICE_CONFIGURATION_PIN_EXCLUSIVE,
                "USB data minus"))
        {
            return KCT_DEVICE_CONFIGURATION_INVALID_ARGUMENT;
        }
    }

    // Audio shares one BCLK/WS pair across its optional TX and RX data lines. None of these I2S connections may overlap
    // a display or storage signal.
    if(peripherals.audio)
    {
        if(!display->audio.output_enabled && !display->audio.input_enabled)
        {
            return KCT_DEVICE_CONFIGURATION_INCOMPLETE;
        }

        const kct_device_configuration_validation_status valid_audio =
            kct_device_configuration_validate_audio_profile(&display->audio, display->microcontroller_chip);

        if(valid_audio != KCT_DEVICE_CONFIGURATION_VALID)
        {
            return valid_audio;
        }

        const kct_device_configuration_profile_pin_list audio_pins =
            kct_device_configuration_profile_audio_pins(&display->audio);

        const char *const names[] =
        {
            "I2S bit clock",
            "I2S word select",
            "I2S output",
            "I2S input",
            "I2S master clock",
            "Audio amplifier enable"
        };

        for(index = 0u; index < audio_pins.count; index++)
        {
            if(!kct_device_configuration_pin_claims_add(claims, &count, audio_pins.values[index],
                    KCT_DEVICE_CONFIGURATION_PIN_EXCLUSIVE, names[index]))
            {
                return KCT_DEVICE_CONFIGURATION_INVALID_ARGUMENT;
            }
        }
    }

    return kct_device_configuration_check_gpio_claims(claims, count, conflict);
}

/// @brief Keep one implementation of the wiring checks for both calling conventions.
kct_device_configuration_validation_status kct_device_configuration_check_active_peripherals(
    const kct_device_configuration_active_profiles *profiles, bool use_sdcard, bool use_usb, bool use_audio,
    kct_device_configuration_pin_conflict *conflict)
{
    const kct_device_configuration_peripherals requested =
    {
        .sdcard = use_sdcard,
        .usb = use_usb,
        .audio = use_audio
    };
    return kct_device_configuration_check_peripheral_pins(profiles, requested, conflict);
}

// End of file.
