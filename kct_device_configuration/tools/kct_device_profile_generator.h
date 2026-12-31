///
/// @file kct_device_profile_generator.h
///
/// @brief Private host-side inputs for the two typed views of a single device.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include "kct_device_configuration_yaml_common.h"

typedef struct
{
    char device_id[160];
    char device_name[160];
    char manufacturer[160];
    char device_model[160];
    char revision[160];
    char chip[160];
    char module[160];
    char sd_card_spi_host[160];
    char esp_now_support[160];
    char wifi_support[160];
    char bluetooth_classic_support[160];
    char bluetooth_ble_support[160];
    int minimum_flash_bytes;
    int minimum_accessible_psram_bytes;
    int digital[14];
    int analog[6];
    int i2c_sda;
    int i2c_scl;
    int spi_cs;
    int spi_sck;
    int spi_mosi;
    int spi_miso;
    int uart_tx;
    int uart_rx;
    int onboard_led;
    int fixed_gpio[8];
    uint64_t seen_fields;
} kct_mcu_profile_configuration;

const kct_device_configuration_yaml_field *kct_mcu_profile_generator_fields(size_t *count);
bool kct_mcu_profile_generator_validate(kct_mcu_profile_configuration *configuration);
bool kct_mcu_profile_generator_write(FILE *output,
    const kct_mcu_profile_configuration *configuration);

typedef struct
{
    const kct_mcu_profile_configuration *board;
    int integrated_controller;
    char display_controller[512];
    char display_interface[512];
    int display_width;
    int display_height;
    int display_rotation;
    int display_chip_select;
    int display_clock;
    int display_data_out;
    int display_data_in;
    int display_data_command;
    int display_data2;
    int display_data3;
    int display_qspi_clock;
    int display_qspi_host;
    int touch_i2c_port;
    int display_reset;
    int display_backlight;
    int display_backlight_active_level;
    int display_gpio_mapping_complete;
    char touch_controller[512];
    char touch_technology[512];
    char touch_interface[512];
    char touch_selection[512];
    int touch_i2c_address;
    int touch_i2c_sda;
    int touch_i2c_scl;
    int touch_reset;
    int touch_interrupt;
    int touch_i2c_clock_khz;
    int touch_runtime_supported;
    char notes_summary[512];
    int display_colour_inversion_enabled;
    char audio_interface[512];
    char audio_codec[512];
    int audio_output_enabled;
    int audio_input_enabled;
    int audio_i2s_port;
    int audio_sample_rate;
    int audio_bits_per_sample;
    int audio_channels;
    int audio_bit_clock;
    int audio_word_select;
    int audio_data_out;
    int audio_data_in;
    int audio_master_clock;
    int audio_amplifier_enable;
    int audio_amplifier_enable_active_level;
    uint64_t seen_fields;
} kct_display_profile_configuration;

const kct_device_configuration_yaml_field *kct_display_profile_generator_fields(size_t *count);
bool kct_display_profile_generator_validate(kct_display_profile_configuration *configuration);
bool kct_display_profile_generator_write(FILE *output,
    const kct_display_profile_configuration *configuration);

// End of file.
