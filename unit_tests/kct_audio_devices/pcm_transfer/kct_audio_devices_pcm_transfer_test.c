///
/// @file kct_audio_devices_pcm_transfer_test.c
///
/// @brief Verify PCM frame alignment, I2S transfers and audio device lifetime.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <string.h>

#include "kct_unit_test_check.h"
#include "kct_audio_devices.h"
#include "kct_audio_devices_es8311.h"
#include "kct_device_configuration.h"

/// @brief Test double for gpio_set_level().
esp_err_t gpio_set_level(gpio_num_t gpio_number, unsigned level)
{
    (void)gpio_number;
    (void)level;
    return ESP_OK;
}

/// @brief Test double for gpio_reset_pin().
esp_err_t gpio_reset_pin(gpio_num_t gpio_number)
{
    (void)gpio_number;
    return ESP_OK;
}

/// @brief Test double for gpio_set_direction().
esp_err_t gpio_set_direction(gpio_num_t gpio_number, int mode)
{
    (void)gpio_number;
    (void)mode;
    return ESP_OK;
}

/// @brief Test double for kct_device_configuration_get_profiles().
kct_device_configuration_active_profiles kct_device_configuration_get_profiles(void)
{
    return (kct_device_configuration_active_profiles){0};
}

/// @brief Test double for kct_device_configuration_validate_audio_profile().
kct_device_configuration_validation_status kct_device_configuration_validate_audio_profile(
    const kct_device_configuration_audio_configuration *configuration, const char *chip)
{
    (void)configuration;
    (void)chip;
    return KCT_DEVICE_CONFIGURATION_VALID;
}

/// @brief Test double for kct_device_configuration_check_active_peripherals().
kct_device_configuration_validation_status kct_device_configuration_check_active_peripherals(
    const kct_device_configuration_active_profiles *profiles, bool storage_enabled, bool usb_enabled,
    bool audio_enabled, kct_device_configuration_pin_conflict *conflict)
{
    (void)profiles;
    (void)storage_enabled;
    (void)usb_enabled;
    (void)audio_enabled;
    (void)conflict;
    return KCT_DEVICE_CONFIGURATION_VALID;
}

typedef struct
{
    struct kct_mock_i2s_channel channel_token;
    unsigned write_count;
    unsigned read_count;
    uint32_t driver_timeout_milliseconds;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture;
    return &fixture;
}

/// @brief Test double for i2s_new_channel().
esp_err_t i2s_new_channel(const i2s_chan_config_t *configuration, i2s_chan_handle_t *transmit_channel,
    i2s_chan_handle_t *receive_channel)
{
    kct_test_fixture *mock = kct_get_fixture();
    (void)configuration;
    if(transmit_channel)
    {
        *transmit_channel = &mock->channel_token;
    }
    if(receive_channel)
    {
        *receive_channel = &mock->channel_token;
    }
    return ESP_OK;
}

/// @brief Test double for i2s_channel_init_std_mode().
esp_err_t i2s_channel_init_std_mode(i2s_chan_handle_t channel, const i2s_std_config_t *configuration)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(channel == &mock->channel_token, __FILE__, __LINE__);
    kct_unit_test_check(configuration->clk_cfg.sample_rate_hz > 0, __FILE__, __LINE__);
    return ESP_OK;
}

/// @brief Test double for i2s_channel_enable().
esp_err_t i2s_channel_enable(i2s_chan_handle_t channel)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(channel == &mock->channel_token, __FILE__, __LINE__);
    return ESP_OK;
}

/// @brief Test double for i2s_channel_disable().
esp_err_t i2s_channel_disable(i2s_chan_handle_t channel)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(channel == &mock->channel_token, __FILE__, __LINE__);
    return ESP_OK;
}

/// @brief Test double for i2s_del_channel().
esp_err_t i2s_del_channel(i2s_chan_handle_t channel)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(channel == &mock->channel_token, __FILE__, __LINE__);
    return ESP_OK;
}

/// @brief Test double for i2s_channel_write().
esp_err_t i2s_channel_write(i2s_chan_handle_t channel, const uint8_t *buffer, size_t byte_count,
    size_t *transferred_bytes, uint32_t timeout_value)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(channel == &mock->channel_token && buffer, __FILE__, __LINE__);
    ++mock->write_count;
    mock->driver_timeout_milliseconds = timeout_value;
    *transferred_bytes = byte_count;
    return ESP_OK;
}

/// @brief Test double for i2s_channel_read().
esp_err_t i2s_channel_read(i2s_chan_handle_t channel, uint8_t *buffer, size_t byte_count, size_t *transferred_bytes,
    uint32_t timeout_value)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(channel == &mock->channel_token && buffer, __FILE__, __LINE__);
    ++mock->read_count;
    mock->driver_timeout_milliseconds = timeout_value;
    memset(buffer, 0x5a, byte_count);
    *transferred_bytes = byte_count;
    return ESP_OK;
}

/// @brief Verify PCM frame alignment, I2S transfers and audio device lifetime.
static void test_pcm_transfer_lifecycle(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_audio_devices audio = {0};
    uint8_t pcm[8] = {0};
    size_t transferred_bytes = 99;

    // Reject transfers before the audio device is initialised.
    kct_unit_test_check(ESP_ERR_INVALID_STATE == kct_audio_devices_write(&audio, pcm, 8, &transferred_bytes, 1),
        __FILE__, __LINE__);
    kct_unit_test_check(0u == transferred_bytes, __FILE__, __LINE__);

    // Configure stereo PCM and initialise both I2S channels.
    kct_device_configuration_audio_configuration configuration =
    {
        .bits_per_sample = 16,
        .channels = 2,
        .sample_rate_hertz = 44100,
        .input_enabled = true,
        .output_enabled = true,
        .amplifier_enable_gpio_number = -1
    };
    kct_unit_test_check(ESP_OK == kct_audio_devices_initialize(&audio, &configuration), __FILE__, __LINE__);
    kct_unit_test_check(audio.initialized, __FILE__, __LINE__);

    // Reject a transfer that does not contain a complete PCM frame.
    kct_unit_test_check(ESP_ERR_INVALID_SIZE == kct_audio_devices_write(&audio, pcm, 3, &transferred_bytes, 1),
        __FILE__, __LINE__);
    kct_unit_test_check(0u == transferred_bytes, __FILE__, __LINE__);
    kct_unit_test_check(0u == mock->write_count, __FILE__, __LINE__);

    // Verify the transferred byte count and the unlimited timeout.
    kct_unit_test_check(ESP_OK == kct_audio_devices_write(&audio, pcm, 8, &transferred_bytes, UINT32_MAX), __FILE__,
        __LINE__);
    kct_unit_test_check(8u == transferred_bytes, __FILE__, __LINE__);
    kct_unit_test_check(UINT32_MAX == mock->driver_timeout_milliseconds, __FILE__, __LINE__);
    kct_unit_test_check(1u == mock->write_count, __FILE__, __LINE__);

    // The audio test uses 10 ms RTOS ticks. I2S takes milliseconds, not ticks:
    // forwarding a positive timeout below one tick must not turn it into a nonblocking call. Check both finite write
    // and read timeouts without changing their units.
    kct_unit_test_check(ESP_OK == kct_audio_devices_write(&audio, pcm, 4u, &transferred_bytes, 25u), __FILE__,
        __LINE__);
    kct_unit_test_check(25u == mock->driver_timeout_milliseconds, __FILE__, __LINE__);

    // Verify received bytes and finite timeout forwarding.
    kct_unit_test_check(ESP_OK == kct_audio_devices_read(&audio, pcm, 4, &transferred_bytes, 5), __FILE__, __LINE__);
    kct_unit_test_check(4u == transferred_bytes, __FILE__, __LINE__);
    kct_unit_test_check(5u == mock->driver_timeout_milliseconds, __FILE__, __LINE__);
    kct_unit_test_check(1u == mock->read_count, __FILE__, __LINE__);
    kct_unit_test_check(0x5a == pcm[0], __FILE__, __LINE__);

    // Release both channels and check the cleared device state.
    kct_unit_test_check(ESP_OK == kct_audio_devices_deinitialize(&audio), __FILE__, __LINE__);
    kct_unit_test_check(!audio.initialized && audio.transmit_channel == NULL && audio.receive_channel == NULL, __FILE__,
        __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_pcm_transfer_lifecycle();
    return 0;
}

// End of file.
