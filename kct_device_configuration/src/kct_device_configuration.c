///
/// @file kct_device_configuration.c
///
/// @brief Returns build-time selected display and MCU-board profiles.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <string.h>

#include "kct_device_configuration_display_with_mcu_devices_build_config.h"
#include "kct_device_configuration_mcu_development_devices.h"
#include "kct_device_configuration.h"

/// @brief Return two borrowed pointers to the immutable generated profiles.
kct_device_configuration_active_profiles kct_device_configuration_get_profiles(void)
{
    return (kct_device_configuration_active_profiles)
    {
        .display = kct_device_configuration_get_display_with_mcu_devices_build_profile(),
        .mcu_board = kct_device_configuration_get_mcu_development_devices_build_profile()
    };
}

/// @brief Derive features from the validated build data without maintaining a second capability table.
kct_device_configuration_features kct_device_configuration_get_features(void)
{
    const kct_device_configuration_active_profiles profiles = kct_device_configuration_get_profiles();
    const kct_device_configuration_profile *display = profiles.display;
    const kct_device_configuration_mcu_development_devices_build_configuration *board = profiles.mcu_board;
    const gpio_num_t *pins = board->fixed_gpio_numbers;

    return (kct_device_configuration_features)
    {
        .has_display = display->display_gpio_mapping_complete,
        .has_touch = display->touch_runtime_supported,
        .has_audio = display->audio.output_enabled || display->audio.input_enabled,
        .has_audio_output = display->audio.output_enabled,
        .has_audio_input = display->audio.input_enabled,
        .has_sdcard_slot = board->sd_card_spi_host != KCT_MCU_DEVELOPMENT_DEVICES_SD_CARD_SPI_HOST_NONE,
        .has_usb_data_pins = pins[KCT_MCU_DEVELOPMENT_DEVICES_FIXED_GPIO_USB_DATA_PLUS] >= 0 &&
            pins[KCT_MCU_DEVELOPMENT_DEVICES_FIXED_GPIO_USB_DATA_MINUS] >= 0,
        .wifi_support = board->wifi_support,
        .bluetooth_ble_support = board->bluetooth_ble_support,
        .bluetooth_classic_support = board->bluetooth_classic_support,
        .esp_now_support = board->esp_now_support
    };
}

/// @brief Build the common identity view for the display profile.
/// @details Copy only the pointers to generated string literals, keeping the original display configuration unchanged.
/// @return An identity value with borrowed strings.
kct_device_configuration_identity kct_device_configuration_get_display_identity(void)
{
    // The identity uses pointers owned by the profile.
    const kct_device_configuration_profile *profile =
        kct_device_configuration_get_display_with_mcu_devices_build_profile();

    return (kct_device_configuration_identity)
    {
        .device_id = profile->device_id,
        .device_name = profile->device_name,
        .manufacturer = profile->manufacturer,
        .model_name = profile->model_name,
        .hardware_revision = profile->hardware_revision,
        .microcontroller_chip = profile->microcontroller_chip,
        .microcontroller_module = profile->microcontroller_module
    };
}

/// @brief Build the common identity view for the MCU-board profile.
/// @details The MCU-board field named device_model is presented as model_name to match the shared identity interface.
/// @return An identity value with borrowed strings.
kct_device_configuration_identity kct_device_configuration_get_mcu_board_identity(void)
{
    // Unlike the display profile, the MCU-board type calls its model device_model.
    const kct_device_configuration_mcu_development_devices_build_configuration *profile =
        kct_device_configuration_get_mcu_development_devices_build_profile();

    return (kct_device_configuration_identity)
    {
        .device_id = profile->device_id,
        .device_name = profile->device_name,
        .manufacturer = profile->manufacturer,
        .model_name = profile->device_model,
        .hardware_revision = profile->hardware_revision,
        .microcontroller_chip = profile->microcontroller_chip,
        .microcontroller_module = profile->microcontroller_module
    };
}

/// @brief Compare configured and detected microcontroller model names.
/// @details The special configured string any accepts any non-empty detected model; a NULL or empty detected name is
/// never accepted.
/// @param configured_chip Requested chip name or any.
/// @param detected_chip Chip name obtained from the running platform.
/// @return true for a compatible, non-empty detected model.
bool kct_device_configuration_chip_is_compatible(const char *configured_chip, const char *detected_chip)
{
    if(configured_chip == NULL || detected_chip == NULL || detected_chip[0] == '\0')
    {
        return false;
    }

    return strcmp(configured_chip, "any") == 0 || strcmp(configured_chip, detected_chip) == 0;
}

// End of file.
