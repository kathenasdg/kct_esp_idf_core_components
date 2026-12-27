///
/// @file kct_device_configuration_audio_profile_validation_test.c
///
/// @brief Verify audio profile format limits and GPIO conflicts.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_device_configuration.h"

/// @brief Exercise inclusive sample-rate limits and format validation.
static void test_audio_format(void)
{
    kct_device_configuration_audio_configuration audio =
    {
        .output_enabled = true,
        .interface_name = "I2S",
        .sample_rate_hertz = 8000u,
        .bits_per_sample = 16u,
        .channels = 1u,
        .bit_clock_gpio_number = 4,
        .word_select_gpio_number = 5,
        .data_out_gpio_number = 6,
        .data_in_gpio_number = GPIO_NUM_NC,
        .master_clock_gpio_number = GPIO_NUM_NC,
        .amplifier_enable_gpio_number = GPIO_NUM_NC
    };
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_VALID ==
            kct_device_configuration_validate_audio_profile(&audio, "ESP32-S3"),
        __FILE__, __LINE__);
    audio.sample_rate_hertz = 96000u;
    audio.bits_per_sample = 32u;
    audio.channels = 2u;
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_VALID ==
            kct_device_configuration_validate_audio_profile(&audio, "ESP32-S3"),
        __FILE__, __LINE__);
    audio.sample_rate_hertz = 96001u;
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_INCOMPLETE ==
            kct_device_configuration_validate_audio_profile(&audio, "ESP32-S3"),
        __FILE__, __LINE__);
    audio.sample_rate_hertz = 7999u;
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_INCOMPLETE ==
            kct_device_configuration_validate_audio_profile(&audio, "ESP32-S3"),
        __FILE__, __LINE__);
    audio.sample_rate_hertz = 48000u;
    audio.bits_per_sample = 24u;
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_INCOMPLETE ==
            kct_device_configuration_validate_audio_profile(&audio, "ESP32-S3"),
        __FILE__, __LINE__);
    audio.bits_per_sample = 16u;
    audio.interface_name = "SPI";
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_UNSUPPORTED_INTERFACE ==
            kct_device_configuration_validate_audio_profile(&audio, "ESP32-S3"),
        __FILE__, __LINE__);
    audio.interface_name = "I2S";

    // GPIO46 is input-only on ESP32-S3; input and output must use different pins.
    audio.data_out_gpio_number = 46;
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_INVALID_GPIO ==
            kct_device_configuration_validate_audio_profile(&audio, "ESP32-S3"),
        __FILE__, __LINE__);
    audio.data_out_gpio_number = 6;
    audio.input_enabled = true;
    audio.data_in_gpio_number = 46;
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_VALID ==
            kct_device_configuration_validate_audio_profile(&audio, "ESP32-S3"),
        __FILE__, __LINE__);
    audio.data_in_gpio_number = 6;
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_CONFLICTING_GPIO ==
            kct_device_configuration_validate_audio_profile(&audio, "ESP32-S3"),
        __FILE__, __LINE__);
    audio.input_enabled = false;
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_INCOMPLETE ==
            kct_device_configuration_validate_audio_profile(&audio, "ESP32-S3"),
        __FILE__, __LINE__);
    kct_unit_test_check(KCT_DEVICE_CONFIGURATION_INVALID_ARGUMENT ==
            kct_device_configuration_validate_audio_profile(NULL, "ESP32-S3"),
        __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_audio_format();
    return 0;
}

// End of file.
