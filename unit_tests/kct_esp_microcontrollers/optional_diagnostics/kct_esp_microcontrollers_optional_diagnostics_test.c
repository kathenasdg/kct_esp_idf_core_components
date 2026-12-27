///
/// @file kct_esp_microcontrollers_optional_diagnostics_test.c
///
/// @brief Verify disabled CPU and wireless diagnostics clear stale output.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_esp_microcontrollers.h"
#include "kct_esp_microcontrollers_cpu_diagnostics.h"

/// @brief Ensure disabled sampling cannot leave a previously valid utilisation result.
static void test_disabled_cpu_diagnostics(void)
{
    kct_esp_microcontrollers_cpu_diagnostics diagnostics =
    {
        .total_runtime = 1000u,
        .idle_runtime = {200u, 300u},
        .busy_permille = {800u, 700u},
        .core_count = 2u,
        .initialized = true,
        .interval_valid = true
    };
    kct_unit_test_check(ESP_ERR_INVALID_ARG == kct_esp_microcontrollers_sample_cpu_diagnostics(NULL), __FILE__,
        __LINE__);
    kct_unit_test_check(ESP_ERR_NOT_SUPPORTED == kct_esp_microcontrollers_sample_cpu_diagnostics(&diagnostics),
        __FILE__, __LINE__);
    kct_unit_test_check(diagnostics.total_runtime == 0u && diagnostics.core_count == 0u, __FILE__, __LINE__);
    kct_unit_test_check(!diagnostics.initialized && !diagnostics.interval_valid, __FILE__, __LINE__);
    for(size_t index = 0u; index < 2u; index++)
    {
        kct_unit_test_check(diagnostics.idle_runtime[index] == 0u && diagnostics.busy_permille[index] == 0u, __FILE__,
            __LINE__);
    }
}

/// @brief All radio checks must report an absent build feature, not a driver failure.
static void test_disabled_radios(void)
{
    esp_err_t (*const radio_checks[])(kct_esp_microcontrollers_wireless_information *) =
    {
        kct_esp_microcontrollers_check_wifi,
        kct_esp_microcontrollers_check_bluetooth_classic,
        kct_esp_microcontrollers_check_bluetooth_ble
    };
    for(size_t index = 0u; index < sizeof(radio_checks) / sizeof(radio_checks[0]); index++)
    {
        kct_esp_microcontrollers_wireless_information information =
        {
            .status = KCT_ESP_MICROCONTROLLERS_WIRELESS_CONTROLLER_ENABLED,
            .check_error = ESP_FAIL,
            .included_in_build = true,
            .chip_has_hardware = true
        };
        kct_unit_test_check(ESP_ERR_INVALID_ARG == radio_checks[index](NULL), __FILE__, __LINE__);
        kct_unit_test_check(ESP_OK == radio_checks[index](&information), __FILE__, __LINE__);
        kct_unit_test_check(information.status == KCT_ESP_MICROCONTROLLERS_WIRELESS_NOT_BUILT, __FILE__, __LINE__);
        kct_unit_test_check(information.check_error == ESP_OK && !information.included_in_build &&
                !information.chip_has_hardware,
            __FILE__, __LINE__);
    }
    kct_unit_test_check(strcmp(kct_esp_microcontrollers_get_wireless_status_name(
        KCT_ESP_MICROCONTROLLERS_WIRELESS_NOT_BUILT),
        "Not included in this build") == 0,
        __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_disabled_cpu_diagnostics();
    test_disabled_radios();
    return 0;
}

// End of file.
