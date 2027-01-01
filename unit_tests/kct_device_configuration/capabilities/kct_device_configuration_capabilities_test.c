///
/// @file kct_device_configuration_capabilities_test.c
///
/// @brief Verify board capabilities, touch addresses and chip-specific GPIO rules.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_device_configuration_capabilities.h"
#include "kct_device_configuration_gpio.h"

/// @brief Verify display controller and interface compatibility.
static void test_display_capabilities(void)
{
    kct_unit_test_check(kct_device_configuration_display_supports_interface("NV3041A", "QSPI"), __FILE__, __LINE__);
    kct_unit_test_check(!kct_device_configuration_display_supports_interface("CO5300", "SPI"), __FILE__, __LINE__);
    kct_unit_test_check(kct_device_configuration_display_supports_interface("ST7796S", "SPI4"), __FILE__, __LINE__);
    kct_unit_test_check(!kct_device_configuration_display_supports_interface("NV3041A", "SPI4"), __FILE__, __LINE__);
    kct_unit_test_check(kct_device_configuration_display_yaml_supports_interface("ST7796S", "SPI4"), __FILE__,
        __LINE__);
    kct_unit_test_check(kct_device_configuration_display_profile_is_ready("ST7796S", "SPI4"), __FILE__, __LINE__);
    kct_unit_test_check(!kct_device_configuration_display_yaml_supports_interface("NV3041A", "SPI4"), __FILE__,
        __LINE__);
    kct_unit_test_check(!kct_device_configuration_display_profile_is_ready("ILI6485", "SPI4"), __FILE__, __LINE__);
    kct_unit_test_check(!kct_device_configuration_display_profile_is_ready(NULL, "SPI4"), __FILE__, __LINE__);
    kct_unit_test_check(!kct_device_configuration_display_yaml_supports_interface("ST7796S", NULL), __FILE__, __LINE__);
    kct_unit_test_check(!kct_device_configuration_display_profile_is_ready("CO5300", "QSPI"), __FILE__, __LINE__);
    kct_unit_test_check(!kct_device_configuration_display_supports_interface(NULL, "SPI"), __FILE__, __LINE__);
}

/// @brief Verify valid and invalid touch controller addresses.
static void test_touch_addresses(void)
{
    const kct_device_configuration_touch_capability *gt = kct_device_configuration_find_touch_capability("GT911");
    const kct_device_configuration_touch_capability *generic =
        kct_device_configuration_find_touch_capability("GENERIC");
    kct_unit_test_check(!kct_device_configuration_touch_address_is_valid(NULL, 0), __FILE__, __LINE__);
    kct_unit_test_check(kct_device_configuration_touch_address_is_valid(generic, 127), __FILE__, __LINE__);
    kct_unit_test_check(kct_device_configuration_touch_address_is_valid(gt, 0x14), __FILE__, __LINE__);
    kct_unit_test_check(kct_device_configuration_touch_address_is_valid(gt, 0x5d), __FILE__, __LINE__);
    kct_unit_test_check(!kct_device_configuration_touch_address_is_valid(gt, 0x38), __FILE__, __LINE__);
    kct_unit_test_check(!kct_device_configuration_touch_address_is_valid(generic, 128), __FILE__, __LINE__);
}

/// @brief Verify optional pins and ESP32-S3 input/output constraints.
static void test_gpio_constraints(void)
{
    kct_unit_test_check(kct_device_configuration_gpio_is_valid_for_chip(GPIO_NUM_NC, "ESP32-S3", true), __FILE__,
        __LINE__);
    kct_unit_test_check(!kct_device_configuration_gpio_is_valid_for_chip(22, "ESP32-S3", false), __FILE__, __LINE__);
    kct_unit_test_check(kct_device_configuration_gpio_is_valid_for_chip(46, "ESP32-S3", false), __FILE__, __LINE__);
    kct_unit_test_check(!kct_device_configuration_gpio_is_valid_for_chip(46, "ESP32-S3", true), __FILE__, __LINE__);
    kct_unit_test_check(!kct_device_configuration_gpio_is_valid_for_chip(49, "ESP32-S3", false), __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_display_capabilities();
    test_touch_addresses();
    test_gpio_constraints();
    return 0;
}

// End of file.
