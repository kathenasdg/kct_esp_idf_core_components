///
/// @file kct_mcu_development_devices_wireless.c
///
/// @brief Read board radio declarations and check current chip readiness.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <string.h>

#include "kct_mcu_development_devices.h"

/// @brief The board declaration is independent of the live driver state.
static esp_err_t kct_mcu_development_devices_check_board_wireless(kct_mcu_development_devices_wireless_report *report,
    kct_mcu_development_devices_wireless_support configured_support,
    esp_err_t (*check)(kct_esp_microcontrollers_wireless_information *))
{
    memset(report, 0, sizeof(*report));
    report->configured_support = configured_support;

    return check(&report->runtime);
}

/// @brief Check local Wi-Fi without changing its settings.
esp_err_t kct_mcu_development_devices_check_wifi(
    kct_mcu_development_devices_wireless_report *report)
{
    if(report == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    const kct_device_configuration_mcu_development_devices_build_configuration
        *profile = kct_device_configuration_get_mcu_development_devices_build_profile();
    if(profile == NULL)
    {
        memset(report, 0, sizeof(*report));
        return ESP_ERR_INVALID_STATE;
    }

    return kct_mcu_development_devices_check_board_wireless(
        report, profile->wifi_support, kct_esp_microcontrollers_check_wifi);
}

/// @brief Check local Bluetooth Classic without changing the driver.
esp_err_t kct_mcu_development_devices_check_bluetooth_classic(
    kct_mcu_development_devices_wireless_report *report)
{
    if(report == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    const kct_device_configuration_mcu_development_devices_build_configuration
        *profile = kct_device_configuration_get_mcu_development_devices_build_profile();
    if(profile == NULL)
    {
        memset(report, 0, sizeof(*report));

        return ESP_ERR_INVALID_STATE;
    }

    return kct_mcu_development_devices_check_board_wireless(report, profile->bluetooth_classic_support,
        kct_esp_microcontrollers_check_bluetooth_classic);
}

/// @brief Check local BLE without changing the driver.
esp_err_t kct_mcu_development_devices_check_bluetooth_ble(
    kct_mcu_development_devices_wireless_report *report)
{
    if(report == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    const kct_device_configuration_mcu_development_devices_build_configuration *profile =
        kct_device_configuration_get_mcu_development_devices_build_profile();
    if(profile == NULL)
    {
        memset(report, 0, sizeof(*report));

        return ESP_ERR_INVALID_STATE;
    }

    return kct_mcu_development_devices_check_board_wireless(report, profile->bluetooth_ble_support,
        kct_esp_microcontrollers_check_bluetooth_ble);
}

/// @brief Explain the profile capability in simple English.
const char *kct_mcu_development_devices_get_wireless_support_name(
    kct_mcu_development_devices_wireless_support support)
{
    switch(support)
    {
        case KCT_MCU_DEVELOPMENT_DEVICES_WIRELESS_AUTO:
            return "Check the running chip";
        case KCT_MCU_DEVELOPMENT_DEVICES_WIRELESS_SUPPORTED:
            return "Supported by board";
        case KCT_MCU_DEVELOPMENT_DEVICES_WIRELESS_NOT_SUPPORTED:
            return "Not supported by board";
        default:
            return "Unknown";
    }
}

// End of file.
