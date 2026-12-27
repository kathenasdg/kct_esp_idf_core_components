///
/// @file kct_device_configuration_display_profile_validation_test.c
///
/// @brief Verify complete display profiles and reject conflicting assignments.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_device_configuration.h"

/// @brief Construct a valid SPI4 display profile with an optional I2C touch controller.
static void test_display_profile(void)
{
    kct_device_configuration_profile profile =
    {
        .device_id = "native_test",
        .microcontroller_chip = "ESP32-S3",
        .display_controller_name = "ST7796S",
        .display_interface = "SPI4",
        .display_gpio_mapping_complete = true,
        .display_driver_supported = true,
        .panel_width_pixels = 320u,
        .panel_height_pixels = 480u,
        .display_chip_select_gpio_number = 4,
        .display_clock_gpio_number = 5,
        .display_data_out_gpio_number = 6,
        .display_data_command_gpio_number = 7,
        .display_data_in_gpio_number = GPIO_NUM_NC,
        .display_qspi_data2_gpio_number = GPIO_NUM_NC,
        .display_qspi_data3_gpio_number = GPIO_NUM_NC,
        .display_reset_gpio_number = GPIO_NUM_NC,
        .display_backlight_gpio_number = GPIO_NUM_NC,
        .display_qspi_clock_frequency_hertz = 40000000u,
        .display_qspi_host = 2u,
        .touch_controller_name = "GT911",
        .touch_interface = "I2C",
        .touch_selection = KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_GT911,
        .touch_i2c_address = 0x14u,
        .touch_i2c_data_gpio_number = 8,
        .touch_i2c_clock_gpio_number = 9,
        .touch_i2c_clock_frequency_hertz = 100000u,
        .touch_reset_gpio_number = GPIO_NUM_NC,
        .touch_interrupt_gpio_number = GPIO_NUM_NC,
        .touch_runtime_supported = true
    };
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_VALID ==
            kct_device_configuration_validate_display_profile(&profile, "ESP32-S3"),
        __FILE__, __LINE__);
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_INCOMPATIBLE_CHIP ==
            kct_device_configuration_validate_display_profile(&profile, "ESP32-C3"),
        __FILE__, __LINE__);
    profile.default_rotation = 45u;
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_INCOMPLETE ==
            kct_device_configuration_validate_display_profile(&profile, NULL),
        __FILE__, __LINE__);
    profile.default_rotation = 90u;
    profile.display_qspi_clock_frequency_hertz = 40000001u;
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_INCOMPLETE ==
            kct_device_configuration_validate_display_profile(&profile, NULL),
        __FILE__, __LINE__);
    profile.display_qspi_clock_frequency_hertz = 1000000u;
    profile.touch_i2c_data_gpio_number = 5;
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_CONFLICTING_GPIO ==
            kct_device_configuration_validate_display_profile(&profile, NULL),
        __FILE__, __LINE__);
    profile.touch_i2c_data_gpio_number = 8;
    profile.touch_i2c_address = 0x15u;
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_INCOMPLETE ==
            kct_device_configuration_validate_display_profile(&profile, NULL),
        __FILE__, __LINE__);
    profile.touch_i2c_address = 0x5du;
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_VALID ==
            kct_device_configuration_validate_display_profile(&profile, NULL),
        __FILE__, __LINE__);
    profile.display_controller_name = "Unknown";
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_UNSUPPORTED_CONTROLLER ==
            kct_device_configuration_validate_display_profile(&profile, NULL),
        __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_display_profile();
    return 0;
}

// End of file.
