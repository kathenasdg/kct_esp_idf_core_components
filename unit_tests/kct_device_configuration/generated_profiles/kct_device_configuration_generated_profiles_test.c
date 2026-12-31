///
/// @file kct_device_configuration_generated_profiles_test.c
///
/// @brief Check the two firmware views and inferred features for a real YAML file.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_device_configuration.h"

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
    const kct_device_configuration_features features = kct_device_configuration_get_features();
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
