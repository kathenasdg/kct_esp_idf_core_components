///
/// @file kct_mcu_development_devices_wireless_reporting_test.c
///
/// @brief Verify configured and runtime wireless support reporting.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <string.h>

#include "kct_unit_test_check.h"
#include "kct_mcu_development_devices.h"

typedef struct
{
    kct_device_configuration_mcu_development_devices_build_configuration profile;
    bool profile_available;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture;
    return &fixture;
}

/// @brief Test double for kct_device_configuration_get_mcu_development_devices_build_profile().
const kct_device_configuration_mcu_development_devices_build_configuration *
kct_device_configuration_get_mcu_development_devices_build_profile(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    return mock->profile_available ? &mock->profile : NULL;
}

/// @brief Test double for kct_esp_microcontrollers_check_wifi().
esp_err_t kct_esp_microcontrollers_check_wifi(kct_esp_microcontrollers_wireless_information *information)
{
    information->status = KCT_ESP_MICROCONTROLLERS_WIRELESS_NOT_STARTED;
    return ESP_OK;
}

/// @brief Test double for kct_esp_microcontrollers_check_bluetooth_classic().
esp_err_t kct_esp_microcontrollers_check_bluetooth_classic(kct_esp_microcontrollers_wireless_information *information)
{
    information->status = KCT_ESP_MICROCONTROLLERS_WIRELESS_NO_HARDWARE;
    return ESP_OK;
}

/// @brief Test double for kct_esp_microcontrollers_check_bluetooth_ble().
esp_err_t kct_esp_microcontrollers_check_bluetooth_ble(kct_esp_microcontrollers_wireless_information *information)
{
    information->check_error = ESP_ERR_TIMEOUT;
    return ESP_ERR_TIMEOUT;
}

/// @brief Verify configured and runtime wireless support reporting.
static void test_wireless_reporting(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_mcu_development_devices_wireless_report report;
    kct_unit_test_check(ESP_ERR_INVALID_ARG == kct_mcu_development_devices_check_wifi(NULL), __FILE__, __LINE__);

    // A missing profile must leave a cleared report.
    memset(&report, 0xff, sizeof(report));
    kct_unit_test_check(ESP_ERR_INVALID_STATE == kct_mcu_development_devices_check_wifi(&report), __FILE__, __LINE__);
    kct_unit_test_check(0 == report.runtime.check_error, __FILE__, __LINE__);

    // Combine configured board support with the runtime wireless status.
    mock->profile_available = true;
    mock->profile.wifi_support = KCT_MCU_DEVELOPMENT_DEVICES_WIRELESS_SUPPORTED;
    kct_unit_test_check(ESP_OK == kct_mcu_development_devices_check_wifi(&report), __FILE__, __LINE__);
    kct_unit_test_check(mock->profile.wifi_support == report.configured_support, __FILE__, __LINE__);
    kct_unit_test_check(KCT_ESP_MICROCONTROLLERS_WIRELESS_NOT_STARTED == report.runtime.status, __FILE__, __LINE__);

    // Retain the runtime BLE error in the report.
    kct_unit_test_check(ESP_ERR_TIMEOUT == kct_mcu_development_devices_check_bluetooth_ble(&report), __FILE__,
        __LINE__);
    kct_unit_test_check(ESP_ERR_TIMEOUT == report.runtime.check_error, __FILE__, __LINE__);
    kct_unit_test_check(strcmp("Unknown",
        kct_mcu_development_devices_get_wireless_support_name(
        (kct_mcu_development_devices_wireless_support)999)) == 0,
        __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_wireless_reporting();
    return 0;
}

// End of file.
