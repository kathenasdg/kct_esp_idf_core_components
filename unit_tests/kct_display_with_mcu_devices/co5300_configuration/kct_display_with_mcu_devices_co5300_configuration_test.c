///
/// @file kct_display_with_mcu_devices_co5300_configuration_test.c
///
/// @brief Verify CO5300 configuration requirements and initialisation errors.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_display_with_mcu_devices_co5300.h"
#include "kct_display_with_mcu_devices_chip.h"

typedef struct
{
    unsigned initialization_count;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture;
    return &fixture;
}

/// @brief Test double for kct_display_with_mcu_devices_chip_run_initialization_table().
esp_err_t kct_display_with_mcu_devices_chip_run_initialization_table(kct_display_with_mcu_devices *display)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(display != NULL, __FILE__, __LINE__);
    ++mock->initialization_count;
    return ESP_ERR_TIMEOUT;
}

/// @brief Verify CO5300 configuration requirements and initialisation errors.
static void test_co5300_configuration(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_display_with_mcu_devices_configuration configuration = {0};
    kct_unit_test_check(ESP_ERR_INVALID_ARG == kct_display_with_mcu_devices_co5300_validate_configuration(NULL),
        __FILE__, __LINE__);

    // Select the supported QSPI bus and zero rotation.
    configuration.bus = KCT_DISPLAY_WITH_MCU_DEVICES_BUS_QSPI;
    configuration.rotation = KCT_DISPLAY_WITH_MCU_DEVICES_ROTATION_ZERO;
    kct_unit_test_check(ESP_ERR_NOT_SUPPORTED ==
            kct_display_with_mcu_devices_co5300_validate_configuration(&configuration),
        __FILE__, __LINE__);

    // A non-empty initialisation table is required.
    configuration.initialization_command_count = 1;
    kct_unit_test_check(ESP_OK == kct_display_with_mcu_devices_co5300_validate_configuration(&configuration), __FILE__,
        __LINE__);

    // Reject unsupported inversion.
    configuration.colour_inversion_enabled = true;
    kct_unit_test_check(ESP_ERR_NOT_SUPPORTED ==
            kct_display_with_mcu_devices_co5300_validate_configuration(&configuration),
        __FILE__, __LINE__);

    // Return the initialisation table error unchanged.
    kct_display_with_mcu_devices display = {0};
    kct_unit_test_check(ESP_ERR_TIMEOUT == kct_display_with_mcu_devices_co5300_initialize(&display), __FILE__,
        __LINE__);
    kct_unit_test_check(1u == mock->initialization_count, __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_co5300_configuration();
    return 0;
}

// End of file.
