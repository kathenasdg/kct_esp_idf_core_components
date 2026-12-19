///
/// @file kct_display_with_mcu_devices_ili6485.c
///
/// @brief ILI6485 panel-specific startup and rotation.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_display_with_mcu_devices_ili6485.h"
#include "kct_display_with_mcu_devices_chip.h"
#include "kct_display_with_mcu_devices_protocol.h"

/// @brief Validate ILI6485 bus and controller-specific startup rules.
esp_err_t kct_display_with_mcu_devices_ili6485_validate_configuration(
    const kct_display_with_mcu_devices_configuration *configuration)
{
    if(configuration == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    if(configuration->bus != KCT_DISPLAY_WITH_MCU_DEVICES_BUS_SOFTWARE_SPI ||
        configuration->colour_inversion_enabled)
    {
        return ESP_ERR_NOT_SUPPORTED;
    }

    return ESP_OK;
}

/// @brief Initialise the ILI6485 from its panel startup table.
esp_err_t kct_display_with_mcu_devices_ili6485_initialize(kct_display_with_mcu_devices *display)
{
    if(display->configuration.initialization_command_count == 0u)
    {
        return ESP_ERR_NOT_SUPPORTED;
    }

    return kct_display_with_mcu_devices_chip_run_initialization_table(display);
}

// End of file.
