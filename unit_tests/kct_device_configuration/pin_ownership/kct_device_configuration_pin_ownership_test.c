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

/// @brief Optional wiring matters only when the corresponding peripheral is requested.
static void test_peripheral_selection(void)
{
    const kct_device_configuration_profile display =
    {
        .display_chip_select_gpio_number = 1,
        .display_clock_gpio_number = 2,
        .display_data_out_gpio_number = 3,
        .display_data_in_gpio_number = 4,
        .display_data_command_gpio_number = 5,
        .display_reset_gpio_number = 6,
        .display_backlight_gpio_number = 7
    };
    const kct_device_configuration_mcu_development_devices_build_configuration board =
    {
        .sd_card_spi_host = KCT_MCU_DEVELOPMENT_DEVICES_SD_CARD_SPI_HOST_SPI2,
        .fixed_gpio_numbers =
        {
            [KCT_MCU_DEVELOPMENT_DEVICES_FIXED_GPIO_SD_CARD_CHIP_SELECT] = 8,
            [KCT_MCU_DEVELOPMENT_DEVICES_FIXED_GPIO_SD_CARD_COMMAND] = 9,
            [KCT_MCU_DEVELOPMENT_DEVICES_FIXED_GPIO_SD_CARD_CLOCK] = 10,
            [KCT_MCU_DEVELOPMENT_DEVICES_FIXED_GPIO_SD_CARD_DATA_ZERO] = 11,
            [KCT_MCU_DEVELOPMENT_DEVICES_FIXED_GPIO_USB_DATA_PLUS] = 8,
            [KCT_MCU_DEVELOPMENT_DEVICES_FIXED_GPIO_USB_DATA_MINUS] = 12
        }
    };
    const kct_device_configuration_active_profiles profiles = {.display = &display, .mcu_board = &board};
    kct_device_configuration_pin_conflict conflict = {0};
    kct_device_configuration_peripherals requested = {.sdcard = true};
    kct_unit_test_check(kct_device_configuration_check_peripheral_pins(&profiles, requested, NULL) ==
        KCT_DEVICE_CONFIGURATION_VALID, __FILE__, __LINE__);
    requested.usb = true;
    kct_unit_test_check(kct_device_configuration_check_peripheral_pins(&profiles, requested, &conflict) ==
        KCT_DEVICE_CONFIGURATION_CONFLICTING_GPIO, __FILE__, __LINE__);
    kct_unit_test_check(conflict.gpio == 8, __FILE__, __LINE__);
    kct_unit_test_check(kct_device_configuration_check_active_peripherals(&profiles, true, true, false, NULL) ==
        KCT_DEVICE_CONFIGURATION_CONFLICTING_GPIO, __FILE__, __LINE__);
    requested.sdcard = false;
    kct_unit_test_check(kct_device_configuration_check_peripheral_pins(&profiles, requested, NULL) ==
        KCT_DEVICE_CONFIGURATION_VALID, __FILE__, __LINE__);
    requested.audio = true;
    kct_unit_test_check(kct_device_configuration_check_peripheral_pins(&profiles, requested, NULL) ==
        KCT_DEVICE_CONFIGURATION_INCOMPLETE, __FILE__, __LINE__);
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
    test_peripheral_selection();
    return 0;
}

// End of file.
