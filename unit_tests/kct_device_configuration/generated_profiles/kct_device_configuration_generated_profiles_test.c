///
/// @file kct_device_configuration_generated_profiles_test.c
///
/// @brief Check the two firmware views and inferred features for a real YAML file.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_device_configuration.h"

/// @brief Exercise hand-constructed profiles that bypass the YAML generator.
static void kct_test_fixed_wiring(kct_device_configuration_active_profiles profiles)
{
    kct_device_configuration_mcu_development_devices_build_configuration board = *profiles.mcu_board;
    profiles.mcu_board = &board;
    const kct_device_configuration_peripherals usb = {.usb = true};
    const kct_device_configuration_peripherals sd = {.sdcard = true};
    kct_device_configuration_pin_conflict conflict = {0};
    gpio_num_t *pins = board.fixed_gpio_numbers;

    pins[KCT_MCU_DEVELOPMENT_DEVICES_FIXED_GPIO_USB_DATA_MINUS] = GPIO_NUM_NC;
    kct_unit_test_check(kct_device_configuration_validate_profiles(&profiles, "ESP32-S3") ==
        KCT_DEVICE_CONFIGURATION_INCOMPLETE, __FILE__, __LINE__);
    kct_unit_test_check(kct_device_configuration_check_peripheral_pins(&profiles, usb, NULL) ==
        KCT_DEVICE_CONFIGURATION_INCOMPLETE, __FILE__, __LINE__);
    kct_unit_test_check(kct_device_configuration_check_peripheral_pins(&profiles, sd, NULL) ==
        KCT_DEVICE_CONFIGURATION_VALID, __FILE__, __LINE__);

    pins[KCT_MCU_DEVELOPMENT_DEVICES_FIXED_GPIO_USB_DATA_MINUS] = 63;
    kct_unit_test_check(kct_device_configuration_check_peripheral_pins(&profiles, usb, NULL) ==
        KCT_DEVICE_CONFIGURATION_INVALID_GPIO, __FILE__, __LINE__);
    pins[KCT_MCU_DEVELOPMENT_DEVICES_FIXED_GPIO_USB_DATA_MINUS] =
        pins[KCT_MCU_DEVELOPMENT_DEVICES_FIXED_GPIO_USB_DATA_PLUS];
    kct_unit_test_check(kct_device_configuration_validate_profiles(&profiles, "ESP32-S3") ==
        KCT_DEVICE_CONFIGURATION_CONFLICTING_GPIO, __FILE__, __LINE__);
    kct_unit_test_check(kct_device_configuration_check_peripheral_pins(&profiles, usb, &conflict) ==
        KCT_DEVICE_CONFIGURATION_CONFLICTING_GPIO, __FILE__, __LINE__);
    kct_unit_test_check(conflict.gpio == pins[KCT_MCU_DEVELOPMENT_DEVICES_FIXED_GPIO_USB_DATA_PLUS],
        __FILE__, __LINE__);

    pins[KCT_MCU_DEVELOPMENT_DEVICES_FIXED_GPIO_SD_CARD_CLOCK] = 63;
    kct_unit_test_check(kct_device_configuration_check_peripheral_pins(&profiles, sd, NULL) ==
        KCT_DEVICE_CONFIGURATION_INVALID_GPIO, __FILE__, __LINE__);
    pins[KCT_MCU_DEVELOPMENT_DEVICES_FIXED_GPIO_SD_CARD_CLOCK] = GPIO_NUM_NC;
    kct_unit_test_check(kct_device_configuration_check_peripheral_pins(&profiles, sd, NULL) ==
        KCT_DEVICE_CONFIGURATION_INCOMPLETE, __FILE__, __LINE__);
}

int main(int argc, char **argv)
{
    kct_unit_test_check(argc == 2, __FILE__, __LINE__);
    const char *name = argv[1];
    const bool guition = strcmp(name, "guition_jc4827w543c") == 0;
    const bool waveshare = strcmp(name, "waveshare_esp32_s3_touch_lcd_4b") == 0;
    const bool keyestudio = strcmp(name, "keyestudio_esp32_s3_pro") == 0;
    const bool generic = strcmp(name, "generic") == 0;
    const bool screen = guition || waveshare;

    const kct_device_configuration_active_profiles profiles = kct_device_configuration_get_profiles();
    const kct_device_configuration_identity identity = kct_device_configuration_get_identity();
    kct_unit_test_check(strcmp(identity.device_id, name) == 0, __FILE__, __LINE__);
    kct_unit_test_check(strcmp(identity.model_name, profiles.mcu_board->device_model) == 0, __FILE__, __LINE__);
    const kct_device_configuration_features features = kct_device_configuration_get_features();
    const kct_device_configuration_peripherals sd = {.sdcard = true};
    const kct_device_configuration_peripherals usb = {.usb = true};
    const kct_device_configuration_validation_status valid = KCT_DEVICE_CONFIGURATION_VALID;
    const kct_device_configuration_validation_status missing = KCT_DEVICE_CONFIGURATION_INCOMPLETE;
    kct_unit_test_check(kct_device_configuration_check_peripheral_pins(&profiles, sd, NULL) ==
        (features.has_sdcard_slot ? valid : missing), __FILE__, __LINE__);
    kct_unit_test_check(kct_device_configuration_check_peripheral_pins(&profiles, usb, NULL) ==
        (features.has_usb_data_pins ? valid : missing), __FILE__, __LINE__);
    if(guition)
    {
        kct_test_fixed_wiring(profiles);
    }

    kct_unit_test_check(strcmp(profiles.display->device_id, name) == 0, __FILE__, __LINE__);
    kct_unit_test_check(strcmp(profiles.mcu_board->device_id, name) == 0, __FILE__, __LINE__);
    kct_unit_test_check(strcmp(profiles.display->device_name, profiles.mcu_board->device_name) == 0,
        __FILE__, __LINE__);
    kct_unit_test_check(features.has_display == screen && features.has_touch == screen, __FILE__, __LINE__);
    kct_unit_test_check(features.has_audio == screen && features.has_audio_output == screen, __FILE__, __LINE__);
    kct_unit_test_check(!features.has_audio_input, __FILE__, __LINE__);
    kct_unit_test_check(features.has_sdcard_slot == (guition || keyestudio), __FILE__, __LINE__);
    kct_unit_test_check(features.has_usb_data_pins == !generic, __FILE__, __LINE__);
    kct_unit_test_check(features.wifi_support == profiles.mcu_board->wifi_support, __FILE__, __LINE__);
    kct_unit_test_check(features.esp_now_support == profiles.mcu_board->esp_now_support, __FILE__, __LINE__);
    kct_unit_test_check(features.bluetooth_classic_support != KCT_MCU_DEVELOPMENT_DEVICES_WIRELESS_SUPPORTED,
        __FILE__, __LINE__);

    if(!screen)
    {
        kct_unit_test_check(profiles.display->display_clock_gpio_number == GPIO_NUM_NC, __FILE__, __LINE__);
        kct_unit_test_check(profiles.display->touch_i2c_data_gpio_number == GPIO_NUM_NC, __FILE__, __LINE__);
        kct_unit_test_check(profiles.display->audio.data_out_gpio_number == GPIO_NUM_NC, __FILE__, __LINE__);
        kct_unit_test_check(!profiles.display->display_driver_supported, __FILE__, __LINE__);
    }

    const kct_device_configuration_validation_status status =
        kct_device_configuration_validate_profiles(&profiles, "ESP32-S3");
    const kct_device_configuration_validation_status expected =
        generic ? KCT_DEVICE_CONFIGURATION_INCOMPLETE : KCT_DEVICE_CONFIGURATION_VALID;
    if(status != expected)
    {
        fprintf(stderr, "%s: %s\n", name, kct_device_configuration_validation_message(status));
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

// End of file.
