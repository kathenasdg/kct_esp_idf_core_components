///
/// @file kct_device_configuration_pin_ownership_test.c
///
/// @brief Verify GPIO sharing rules and conflict diagnostics.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_device_configuration.h"

/// @brief Only identical I2C signal roles may share a physical pin.
static void test_gpio_sharing(void)
{
    kct_device_configuration_pin_claim claims[] =
    {
        {8, KCT_DEVICE_CONFIGURATION_PIN_I2C_DATA, "Touch"},
        {8, KCT_DEVICE_CONFIGURATION_PIN_I2C_DATA, "Expander"},
        {9, KCT_DEVICE_CONFIGURATION_PIN_I2C_CLOCK, "Touch"},
        {9, KCT_DEVICE_CONFIGURATION_PIN_I2C_CLOCK, "Expander"},
        {GPIO_NUM_NC, KCT_DEVICE_CONFIGURATION_PIN_EXCLUSIVE, NULL}
    };
    kct_device_configuration_pin_conflict conflict = {0};
    const size_t count = sizeof(claims) / sizeof(claims[0]);

    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_VALID ==
            kct_device_configuration_check_gpio_claims(claims, count, &conflict),
        __FILE__, __LINE__);
    kct_unit_test_check(GPIO_NUM_NC == conflict.gpio, __FILE__, __LINE__);
    kct_unit_test_check(conflict.first_owner == NULL && conflict.second_owner == NULL, __FILE__, __LINE__);

    // A clock cannot share a data pin, and exclusive pins cannot be shared at all.
    claims[1].role = KCT_DEVICE_CONFIGURATION_PIN_I2C_CLOCK;
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_CONFLICTING_GPIO ==
            kct_device_configuration_check_gpio_claims(claims, count, &conflict),
        __FILE__, __LINE__);
    kct_unit_test_check(conflict.gpio == 8, __FILE__, __LINE__);
    kct_unit_test_check(strcmp(conflict.first_owner, "Touch") == 0, __FILE__, __LINE__);
    kct_unit_test_check(strcmp(conflict.second_owner, "Expander") == 0, __FILE__, __LINE__);
    claims[0].role = KCT_DEVICE_CONFIGURATION_PIN_EXCLUSIVE;
    claims[1].role = KCT_DEVICE_CONFIGURATION_PIN_EXCLUSIVE;
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_CONFLICTING_GPIO ==
            kct_device_configuration_check_gpio_claims(claims, count, NULL),
        __FILE__, __LINE__);

    claims[1].gpio = 10;
    claims[1].owner = NULL;
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_INVALID_ARGUMENT ==
            kct_device_configuration_check_gpio_claims(claims, count, &conflict),
        __FILE__, __LINE__);
    kct_unit_test_check(GPIO_NUM_NC == conflict.gpio, __FILE__, __LINE__);
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_INVALID_ARGUMENT ==
            kct_device_configuration_check_gpio_claims(NULL, 1u, NULL),
        __FILE__, __LINE__);
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_VALID == kct_device_configuration_check_gpio_claims(NULL, 0u, NULL),
        __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    const kct_device_configuration_active_profiles profiles = kct_device_configuration_get_profiles();
    kct_unit_test_check(profiles.display != NULL && profiles.mcu_board != NULL, __FILE__, __LINE__);
    kct_unit_test_check(profiles.display == kct_device_configuration_get_display_with_mcu_devices_build_profile(),
        __FILE__, __LINE__);
    kct_unit_test_check(profiles.mcu_board == kct_device_configuration_get_mcu_development_devices_build_profile(),
        __FILE__, __LINE__);

    test_gpio_sharing();
    return 0;
}

// End of file.
