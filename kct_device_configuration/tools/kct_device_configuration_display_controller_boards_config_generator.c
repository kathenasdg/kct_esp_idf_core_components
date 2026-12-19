///
/// @file kct_device_configuration_display_with_mcu_devices_config_generator.c
///
/// @brief Validate display-with-MCU device YAML and generate C configuration.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "kct_device_configuration_yaml_common.h"
#include "kct_device_configuration_capabilities.h"

/// @brief Maximum text length for a scalar in the display/touch schema.
/// @note This is a build-host limit rather than a firmware allocation.
enum
{
    TEXT_CAPACITY = 512
};

/// @brief One bit index per recognised YAML field for presence tracking.
/// @details The final FIELD_COUNT gives the size of the required-fields mask.
typedef enum
{
    FIELD_DEVICE_ID = 0,
    FIELD_DEVICE_NAME,
    FIELD_MANUFACTURER,
    FIELD_DEVICE_MODEL,
    FIELD_REVISION,
    FIELD_CHIP,
    FIELD_MODULE,
    FIELD_INTEGRATED_CONTROLLER,
    FIELD_DISPLAY_CONTROLLER,
    FIELD_DISPLAY_INTERFACE,
    FIELD_DISPLAY_WIDTH,
    FIELD_DISPLAY_HEIGHT,
    FIELD_DISPLAY_ROTATION,
    FIELD_DISPLAY_CHIP_SELECT,
    FIELD_DISPLAY_CLOCK,
    FIELD_DISPLAY_DATA_OUT,
    FIELD_DISPLAY_DATA_IN,
    FIELD_DISPLAY_DATA_COMMAND,
    FIELD_DISPLAY_RESET,
    FIELD_DISPLAY_BACKLIGHT,
    FIELD_DISPLAY_BACKLIGHT_ACTIVE_LEVEL,
    FIELD_DISPLAY_GPIO_MAPPING_COMPLETE,
    FIELD_TOUCH_CONTROLLER,
    FIELD_TOUCH_TECHNOLOGY,
    FIELD_TOUCH_INTERFACE,
    FIELD_TOUCH_SELECTION,
    FIELD_TOUCH_I2C_ADDRESS,
    FIELD_TOUCH_I2C_SDA,
    FIELD_TOUCH_I2C_SCL,
    FIELD_TOUCH_RESET,
    FIELD_TOUCH_INTERRUPT,
    FIELD_TOUCH_I2C_CLOCK_KHZ,
    FIELD_TOUCH_RUNTIME_SUPPORTED,
    FIELD_NOTES_SUMMARY,
    FIELD_DISPLAY_COLOR_INVERSION_ENABLED,
    FIELD_DISPLAY_DATA2,
    FIELD_DISPLAY_DATA3,
    FIELD_DISPLAY_QSPI_CLOCK,
    FIELD_DISPLAY_QSPI_HOST,
    FIELD_TOUCH_I2C_PORT,
    FIELD_AUDIO_INTERFACE,
    FIELD_AUDIO_CODEC,
    FIELD_AUDIO_OUTPUT_ENABLED,
    FIELD_AUDIO_INPUT_ENABLED,
    FIELD_AUDIO_I2S_PORT,
    FIELD_AUDIO_SAMPLE_RATE,
    FIELD_AUDIO_BITS_PER_SAMPLE,
    FIELD_AUDIO_CHANNELS,
    FIELD_AUDIO_BIT_CLOCK,
    FIELD_AUDIO_WORD_SELECT,
    FIELD_AUDIO_DATA_OUT,
    FIELD_AUDIO_DATA_IN,
    FIELD_AUDIO_MASTER_CLOCK,
    FIELD_AUDIO_AMPLIFIER_ENABLE,
    FIELD_AUDIO_AMPLIFIER_ENABLE_ACTIVE_LEVEL,
    FIELD_COUNT
} config_field;

typedef struct
{
    char device_id[TEXT_CAPACITY];
    char device_name[TEXT_CAPACITY];
    char manufacturer[TEXT_CAPACITY];
    char device_model[TEXT_CAPACITY];
    char revision[TEXT_CAPACITY];
    char chip[TEXT_CAPACITY];
    char module[TEXT_CAPACITY];
    int integrated_controller;
    char display_controller[TEXT_CAPACITY];
    char display_interface[TEXT_CAPACITY];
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
    char touch_controller[TEXT_CAPACITY];
    char touch_technology[TEXT_CAPACITY];
    char touch_interface[TEXT_CAPACITY];
    char touch_selection[TEXT_CAPACITY];
    int touch_i2c_address;
    int touch_i2c_sda;
    int touch_i2c_scl;
    int touch_reset;
    int touch_interrupt;
    int touch_i2c_clock_khz;
    int touch_runtime_supported;
    char notes_summary[TEXT_CAPACITY];
    int display_color_inversion_enabled;
    char audio_interface[TEXT_CAPACITY];
    char audio_codec[TEXT_CAPACITY];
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
} device_config;

/// @brief Map supported YAML entries directly onto typed configuration members.
static const kct_device_configuration_yaml_field field_descriptors[] =
{
    KCT_YAML_STRING_FIELD(device_config, device_id, "device", "id", FIELD_DEVICE_ID),
    KCT_YAML_STRING_FIELD(device_config, device_name, "device", "name", FIELD_DEVICE_NAME),
    KCT_YAML_STRING_FIELD(device_config, manufacturer, "device", "manufacturer", FIELD_MANUFACTURER),
    KCT_YAML_STRING_FIELD(device_config, device_model, "device", "model", FIELD_DEVICE_MODEL),
    KCT_YAML_STRING_FIELD(device_config, revision, "device", "revision", FIELD_REVISION),
    KCT_YAML_STRING_FIELD(device_config, chip, "device", "chip", FIELD_CHIP),
    KCT_YAML_STRING_FIELD(device_config, module, "device", "module", FIELD_MODULE),
    KCT_YAML_INTEGER_FIELD(device_config, integrated_controller, "device", "integrated_controller",
        FIELD_INTEGRATED_CONTROLLER, -1L, 40000000L),
    KCT_YAML_STRING_FIELD(device_config, display_controller, "display", "controller", FIELD_DISPLAY_CONTROLLER),
    KCT_YAML_STRING_FIELD(device_config, display_interface, "display", "interface", FIELD_DISPLAY_INTERFACE),
    KCT_YAML_INTEGER_FIELD(device_config, display_width, "display", "width", FIELD_DISPLAY_WIDTH, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, display_height, "display", "height",
        FIELD_DISPLAY_HEIGHT, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, display_rotation, "display", "rotation",
        FIELD_DISPLAY_ROTATION, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, display_chip_select, "display", "chip_select_gpio",
        FIELD_DISPLAY_CHIP_SELECT, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, display_clock, "display", "clock_gpio",
        FIELD_DISPLAY_CLOCK, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, display_data_out, "display", "data_out_gpio",
        FIELD_DISPLAY_DATA_OUT, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, display_data_in, "display", "data_in_gpio",
        FIELD_DISPLAY_DATA_IN, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, display_data_command, "display", "data_command_gpio",
        FIELD_DISPLAY_DATA_COMMAND, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, display_data2, "display", "data2_gpio",
        FIELD_DISPLAY_DATA2, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, display_data3, "display", "data3_gpio",
        FIELD_DISPLAY_DATA3, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, display_qspi_clock, "display", "qspi_clock_hz",
        FIELD_DISPLAY_QSPI_CLOCK, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, display_qspi_host, "display", "qspi_host",
        FIELD_DISPLAY_QSPI_HOST, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, touch_i2c_port, "touch", "i2c_port",
        FIELD_TOUCH_I2C_PORT, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, display_reset, "display", "reset_gpio",
        FIELD_DISPLAY_RESET, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, display_backlight, "display", "backlight_gpio",
        FIELD_DISPLAY_BACKLIGHT, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, display_backlight_active_level, "display", "backlight_active_level",
        FIELD_DISPLAY_BACKLIGHT_ACTIVE_LEVEL, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, display_color_inversion_enabled, "display", "color_inversion_enabled",
        FIELD_DISPLAY_COLOR_INVERSION_ENABLED, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, display_gpio_mapping_complete, "display", "gpio_mapping_complete",
        FIELD_DISPLAY_GPIO_MAPPING_COMPLETE, -1L, 40000000L),
    KCT_YAML_STRING_FIELD(device_config, touch_controller, "touch", "controller", FIELD_TOUCH_CONTROLLER),
    KCT_YAML_STRING_FIELD(device_config, touch_technology, "touch", "technology", FIELD_TOUCH_TECHNOLOGY),
    KCT_YAML_STRING_FIELD(device_config, touch_interface, "touch", "interface", FIELD_TOUCH_INTERFACE),
    KCT_YAML_STRING_FIELD(device_config, touch_selection, "touch", "selection", FIELD_TOUCH_SELECTION),
    KCT_YAML_INTEGER_FIELD(device_config, touch_i2c_address, "touch", "i2c_address",
        FIELD_TOUCH_I2C_ADDRESS, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, touch_i2c_sda, "touch", "i2c_sda_gpio",
        FIELD_TOUCH_I2C_SDA, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, touch_i2c_scl, "touch", "i2c_scl_gpio",
        FIELD_TOUCH_I2C_SCL, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, touch_reset, "touch", "reset_gpio", FIELD_TOUCH_RESET, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, touch_interrupt, "touch", "interrupt_gpio",
        FIELD_TOUCH_INTERRUPT, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, touch_i2c_clock_khz, "touch", "i2c_clock_khz",
        FIELD_TOUCH_I2C_CLOCK_KHZ, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, touch_runtime_supported, "touch", "runtime_supported",
        FIELD_TOUCH_RUNTIME_SUPPORTED, -1L, 40000000L),
    KCT_YAML_STRING_FIELD(device_config, audio_interface, "audio", "interface", FIELD_AUDIO_INTERFACE),
    KCT_YAML_STRING_FIELD(device_config, audio_codec, "audio", "codec", FIELD_AUDIO_CODEC),
    KCT_YAML_INTEGER_FIELD(device_config, audio_output_enabled, "audio", "output_enabled",
        FIELD_AUDIO_OUTPUT_ENABLED, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, audio_input_enabled, "audio", "input_enabled",
        FIELD_AUDIO_INPUT_ENABLED, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, audio_i2s_port, "audio", "i2s_port",
        FIELD_AUDIO_I2S_PORT, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, audio_sample_rate, "audio", "sample_rate_hz",
        FIELD_AUDIO_SAMPLE_RATE, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, audio_bits_per_sample, "audio", "bits_per_sample",
        FIELD_AUDIO_BITS_PER_SAMPLE, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, audio_channels, "audio", "channels",
        FIELD_AUDIO_CHANNELS, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, audio_bit_clock, "audio", "bit_clock_gpio",
        FIELD_AUDIO_BIT_CLOCK, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, audio_word_select, "audio", "word_select_gpio",
        FIELD_AUDIO_WORD_SELECT, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, audio_data_out, "audio", "data_out_gpio",
        FIELD_AUDIO_DATA_OUT, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, audio_data_in, "audio", "data_in_gpio",
        FIELD_AUDIO_DATA_IN, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, audio_master_clock, "audio", "master_clock_gpio",
        FIELD_AUDIO_MASTER_CLOCK, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, audio_amplifier_enable, "audio", "amplifier_enable_gpio",
        FIELD_AUDIO_AMPLIFIER_ENABLE, -1L, 40000000L),
    KCT_YAML_INTEGER_FIELD(device_config, audio_amplifier_enable_active_level, "audio", "amplifier_enable_active_level",
        FIELD_AUDIO_AMPLIFIER_ENABLE_ACTIVE_LEVEL, -1L, 40000000L),
    KCT_YAML_STRING_FIELD(device_config, notes_summary, "notes", "summary", FIELD_NOTES_SUMMARY),
};

_Static_assert(FIELD_COUNT < 64, "YAML field mask must fit uint64_t");

/// @brief Compute the seen-field bit for one YAML schema entry.
/// @details Each schema field has a unique enum index so duplicate and
/// missing values can be checked with a 64-bit bitset.
/// @param field Schema field identifier.
/// @return A mask with the field bit set.
static uint64_t field_bit(config_field field)
{
    return UINT64_C(1) << field;
}

/// @brief Parse one field using the shared typed schema.
static bool assign_field(void *configuration, const char *section, const char *key,
    const char *value)
{
    device_config *config = configuration;
    return kct_device_configuration_yaml_assign_field(config, &config->seen_fields,
        field_descriptors, sizeof(field_descriptors) / sizeof(field_descriptors[0]),
        section, key, value, true);
}

/// @brief Check the general YAML GPIO number range.
/// @details An unassigned connection is -1; the generator permits 0–63 otherwise. Chip-specific
/// reserved-pin checks occur when profilesare validated.
/// @param gpio_number Configured GPIO value.
/// @return true for -1 or a number between 0 and 63.
static bool valid_gpio(int gpio_number)
{
    return gpio_number >= -1 && gpio_number <= 63;
}

/// @brief Parse and validate a display/touch YAML device profile.
/// @details Check required fields and value ranges, the declared display-bus
/// wiring, optional touch hardware and the controller capability lists before generating
/// firmware data.
/// @param path Selected input YAML file.
/// @param config Accumulator filled with validated data.
/// @return true when the complete profile passes generator checks.
static bool parse_config(const char *path, device_config *config)
{
    kct_device_configuration_yaml_reader reader;

    if(!kct_device_configuration_yaml_open(&reader, path, TEXT_CAPACITY))
    {
        return false;
    }

    memset(config, 0, sizeof(*config));
    config->display_data2 = -1;
    config->display_data3 = -1;
    // Older profiles without an audio section stay safely disabled.
    strcpy(config->audio_interface, "none");
    strcpy(config->audio_codec, "none");
    config->audio_bit_clock = -1;
    config->audio_word_select = -1;
    config->audio_data_out = -1;
    config->audio_data_in = -1;
    config->audio_master_clock = -1;
    config->audio_amplifier_enable = -1;
    config->audio_amplifier_enable_active_level = 1;

    // QSPI-specific pins and clock are optional at the general schema level;
    // additional checks require them when a full QSPI map is declared.
    const uint64_t required_fields =
        ((UINT64_C(1) << FIELD_COUNT) - UINT64_C(1))
        & ~(field_bit(FIELD_DISPLAY_DATA2) |
        field_bit(FIELD_DISPLAY_DATA3) |
        field_bit(FIELD_DISPLAY_QSPI_CLOCK) |
        field_bit(FIELD_AUDIO_INTERFACE) |
        field_bit(FIELD_AUDIO_CODEC) |
        field_bit(FIELD_AUDIO_OUTPUT_ENABLED) |
        field_bit(FIELD_AUDIO_INPUT_ENABLED) |
        field_bit(FIELD_AUDIO_I2S_PORT) |
        field_bit(FIELD_AUDIO_SAMPLE_RATE) |
        field_bit(FIELD_AUDIO_BITS_PER_SAMPLE) |
        field_bit(FIELD_AUDIO_CHANNELS) |
        field_bit(FIELD_AUDIO_BIT_CLOCK) |
        field_bit(FIELD_AUDIO_WORD_SELECT) |
        field_bit(FIELD_AUDIO_DATA_OUT) |
        field_bit(FIELD_AUDIO_DATA_IN) |
        field_bit(FIELD_AUDIO_MASTER_CLOCK) |
        field_bit(FIELD_AUDIO_AMPLIFIER_ENABLE) |
        field_bit(FIELD_AUDIO_AMPLIFIER_ENABLE_ACTIVE_LEVEL));

    bool success = kct_device_configuration_yaml_read_fields(&reader, config, assign_field);
    if(success && (config->seen_fields & required_fields) != required_fields)
    {
        fprintf(stderr, "YAML configuration is incomplete (seen 0x%" PRIx64
            ", required 0x%" PRIx64 ")\n", config->seen_fields, required_fields);
        success = false;
    }

    if(!success)
    {
        return false;
    }

    if(config->device_id[0] == '\0' || config->device_name[0] == '\0' ||
        config->chip[0] == '\0' || config->display_controller[0] == '\0' ||
        config->touch_controller[0] == '\0')
    {
        fprintf(stderr,
            "device.id/name/chip and display/touch controller names "
            "must be set\n");

        return false;
    }

    if(strcmp(config->chip, "any") != 0 && strcmp(config->chip, "ESP32-S3") != 0)
    {
        fprintf(stderr, "Unsupported device.chip '%s' (supported: any, ESP32-S3)\n", config->chip);

        return false;
    }

    if(config->integrated_controller < 0 || config->integrated_controller > 1 ||
        config->display_gpio_mapping_complete < 0 ||
        config->display_gpio_mapping_complete > 1 ||
        config->touch_runtime_supported < 0 || config->touch_runtime_supported > 1 ||
        config->display_color_inversion_enabled < 0 ||
        config->display_color_inversion_enabled > 1 ||
        config->display_backlight_active_level < 0 ||
        config->display_backlight_active_level > 1)
    {
        fprintf(stderr, "Boolean YAML fields and display.backlight_active_level must be 0 or 1\n");

        return false;
    }

    int gpio_values[13];
    gpio_values[0] = config->display_chip_select;
    gpio_values[1] = config->display_clock;
    gpio_values[2] = config->display_data_out;
    gpio_values[3] = config->display_data_in;
    gpio_values[4] = config->display_data_command;
    gpio_values[5] = config->display_reset;
    gpio_values[6] = config->display_backlight;
    gpio_values[7] = config->touch_i2c_sda;
    gpio_values[8] = config->touch_i2c_scl;
    gpio_values[9] = config->touch_reset;
    gpio_values[10] = config->touch_interrupt;
    gpio_values[11] = config->display_data2;
    gpio_values[12] = config->display_data3;

    if(config->display_width < 0 || config->display_width > 4096 ||
        config->display_height < 0 || config->display_height > 4096 ||
        (config->display_rotation != 0 && config->display_rotation != 90 &&
        config->display_rotation != 180 && config->display_rotation != 270))
    {
        fprintf(stderr, "Invalid display geometry or rotation\n");

        return false;
    }

    for(size_t gpio_index = 0u; gpio_index < sizeof(gpio_values) /
        sizeof(gpio_values[0]); gpio_index++)
    {
            if(!valid_gpio(gpio_values[gpio_index]))
            {
                fprintf(stderr,
                    "GPIO assignments must be -1 or in the range 0..63\n");

                return false;
            }
    }

    if(config->touch_i2c_address < -1 || config->touch_i2c_address > 127 ||
        config->touch_i2c_clock_khz < 0 || config->touch_i2c_clock_khz > 1000)
    {
        fprintf(stderr, "Invalid touch I2C address or clock frequency\n");

        return false;
    }

    if(strcmp(config->display_controller, "unknown") != 0 &&
        kct_device_configuration_find_display_capability(config->display_controller) == NULL)
    {
        fprintf(stderr, "Unsupported display.controller '%s'\n", config->display_controller);

        return false;
    }

    if(strcmp(config->touch_selection, "none") != 0 &&
        strcmp(config->touch_selection, "automatic") != 0 &&
        strcmp(config->touch_selection, "gt911") != 0 &&
        strcmp(config->touch_selection, "ft6336u") != 0 &&
        strcmp(config->touch_selection, "cst816s") != 0 &&
        strcmp(config->touch_selection, "cst9220") != 0 &&
        strcmp(config->touch_selection, "generic") != 0 &&
        strcmp(config->touch_selection, "unsupported") != 0)
    {
        fprintf(stderr, "Unsupported touch.selection '%s'\n", config->touch_selection);

        return false;
    }

    if(config->display_qspi_host != 1 && config->display_qspi_host != 2)
    {
        fprintf(stderr, "display.qspi_host must be 1 (SPI2) or 2 (SPI3)\n");

        return false;
    }

    if(config->touch_i2c_port < 0 || config->touch_i2c_port > 1)
    {
        fprintf(stderr, "touch.i2c_port must be 0 or 1\n");

        return false;
    }

    if(config->display_qspi_clock < 0 || config->display_qspi_clock > 40000000)
    {
        fprintf(stderr, "Invalid display.qspi_clock_hz (expected 0..40000000)\n");

        return false;
    }

    // Strict bus-wiring checks apply only when the profile declares a complete map; a
    // generic/unwired template remains representable.
    if(config->display_gpio_mapping_complete != 0)
    {
        const bool quad = strcmp(config->display_interface, "QSPI") == 0;
        int used_display_pins[8];
        size_t count = 0u;
        used_display_pins[count++] = config->display_chip_select;
        used_display_pins[count++] = config->display_clock;
        used_display_pins[count++] = config->display_data_out;
        if(quad)
        {
            if(!kct_device_configuration_display_yaml_supports_interface(
                config->display_controller, config->display_interface) ||
                config->display_qspi_clock < 1000000 ||
                config->display_data_command != -1)
            {
                    fprintf(stderr, "QSPI requires a supported controller, >=1 MHz and no D/C GPIO\n");

                    return false;
            }
            used_display_pins[count++] = config->display_data_in;
            used_display_pins[count++] = config->display_data2;
            used_display_pins[count++] = config->display_data3;
        }
        else if ((strcmp(config->display_interface, "SPI") == 0 ||
            strcmp(config->display_interface, "SPI4") == 0) &&
            kct_device_configuration_display_yaml_supports_interface(
            config->display_controller, config->display_interface))
        {
                if(strcmp(config->display_interface, "SPI4") == 0 &&
                    (config->display_qspi_clock < 1000000 ||
                    strcmp(config->display_controller, "ST7796S") != 0))
                {
                    fprintf(stderr, "SPI4 requires ST7796S and a clock of >=1 MHz\n");

                     return false;
                }
                used_display_pins[count++] = config->display_data_command;
        }
        else if(strcmp(config->display_interface, "RGB") == 0 &&
            strcmp(config->device_id, "waveshare_esp32_s3_touch_lcd_4b") == 0 &&
            strcmp(config->display_controller, "ST7701S") == 0 &&
            config->display_chip_select == 0 &&
            config->display_clock == 2 &&
            config->display_data_out == 1 &&
            config->display_data_command == -1)
        {
            // Pins 0, 2, 1 belong to the TCA9554, not to the MCU.
            // RGB timing and MCU GPIOs are held in the board driver.
        }
        else
        {
            fprintf(stderr, "Unsupported or incomplete display bus wiring\n");

            return false;
        }

        if(config->display_reset >= 0)
        {
            used_display_pins[count++] = config->display_reset;
        }

        if(config->display_backlight >= 0)
        {
            used_display_pins[count++] = config->display_backlight;
        }

        for(size_t i = 0u; i < count; i++)
        {
            if(used_display_pins[i] < 0)
            {
                fprintf(stderr, "Complete display map has missing bus GPIO\n");
                return false;
            }

            for(size_t j = i + 1u; j < count; j++)
            {
                if(used_display_pins[i] == used_display_pins[j])
                {
                    fprintf(stderr, "Complete display map reuses a GPIO\n");

                    return false;
                }
            }
        }
    }

    // An active touch driver needs real I2C pins, a valid address and a selection which identifies
    // the declared controller.
    if(config->touch_runtime_supported != 0)
    {
        const kct_device_configuration_touch_capability *touch =
            kct_device_configuration_find_touch_capability(config->touch_controller);
            
        if(touch == NULL ||
            strcmp(
                config->touch_interface, "I2C") != 0 ||
                config->touch_i2c_address < 0 ||
                config->touch_i2c_sda < 0 ||
                config->touch_i2c_scl < 0 ||
                config->touch_i2c_clock_khz == 0 ||
            !kct_device_configuration_touch_selection_matches(
                config->touch_selection,
                config->touch_controller) ||
            !kct_device_configuration_touch_address_is_valid(
                config->touch_controller,
                config->touch_i2c_address))
        {
            fprintf(stderr, "Runtime touch requires a matching I2C controller, address and pins\n");

            return false;
        }
    }

    // New YAML files must specify a coherent, correctly wired audio bus. An omitted audio section
    // is kept disabled for older device files.
    const bool audio_active =
        config->audio_output_enabled != 0 ||
        config->audio_input_enabled != 0;

    if((config->audio_output_enabled != 0 &&
        config->audio_output_enabled != 1) ||
        (config->audio_input_enabled != 0 &&
        config->audio_input_enabled != 1) ||
        (config->audio_amplifier_enable_active_level != 0 &&
        config->audio_amplifier_enable_active_level != 1) ||
        (strcmp(config->audio_interface, "none") != 0 &&
        strcmp(config->audio_interface, "I2S") != 0) ||
        (audio_active != (strcmp(config->audio_interface, "I2S") == 0)))
    {
        fprintf(stderr, "Invalid audio interface or enable flags\n");

        return false;
    }

    if(strcmp(config->audio_codec, "none") != 0 &&
        strcmp(config->audio_codec, "ES8311") != 0)
    {
        fprintf(stderr, "Unsupported audio.codec name\n");

        return false;
    }

    if(audio_active)
    {
        const uint64_t audio_required =
            field_bit(FIELD_AUDIO_INTERFACE) |
            field_bit(FIELD_AUDIO_OUTPUT_ENABLED) |
            field_bit(FIELD_AUDIO_INPUT_ENABLED) |
            field_bit(FIELD_AUDIO_I2S_PORT) |
            field_bit(FIELD_AUDIO_SAMPLE_RATE) |
            field_bit(FIELD_AUDIO_BITS_PER_SAMPLE) |
            field_bit(FIELD_AUDIO_CHANNELS) |
            field_bit(FIELD_AUDIO_BIT_CLOCK) |
            field_bit(FIELD_AUDIO_WORD_SELECT) |
            field_bit(FIELD_AUDIO_DATA_OUT) |
            field_bit(FIELD_AUDIO_DATA_IN) |
            field_bit(FIELD_AUDIO_MASTER_CLOCK) |
            field_bit(FIELD_AUDIO_AMPLIFIER_ENABLE) |
            field_bit(FIELD_AUDIO_AMPLIFIER_ENABLE_ACTIVE_LEVEL);

        if((config->seen_fields & audio_required) != audio_required ||
            config->audio_i2s_port < 0 ||
            config->audio_i2s_port > 1 ||
            config->audio_sample_rate < 8000 ||
            config->audio_sample_rate > 96000 ||
            (config->audio_bits_per_sample != 16 &&
            config->audio_bits_per_sample != 32) ||
            (config->audio_channels != 1 &&
            config->audio_channels != 2) ||
            !valid_gpio(config->audio_bit_clock) ||
            !valid_gpio(config->audio_word_select) ||
            !valid_gpio(config->audio_data_out) ||
            !valid_gpio(config->audio_data_in) ||
            !valid_gpio(config->audio_master_clock) ||
            !valid_gpio(config->audio_amplifier_enable) ||
            config->audio_bit_clock < 0 ||
            config->audio_word_select < 0 ||
            (config->audio_output_enabled &&
            config->audio_data_out < 0) ||
            (config->audio_input_enabled &&
            config->audio_data_in < 0) ||
            (!config->audio_output_enabled &&
            config->audio_data_out >= 0) ||
            (!config->audio_input_enabled &&
            config->audio_data_in >= 0) ||
            (!config->audio_output_enabled &&
            config->audio_amplifier_enable >= 0))
        {
            fprintf(stderr, "Invalid I2S audio configuration or wiring\n");

            return false;
        }

        const int pins[] =
        {
            config->audio_bit_clock,
            config->audio_word_select,
            config->audio_data_out,
            config->audio_data_in,
            config->audio_master_clock,
            config->audio_amplifier_enable
        };

        for(size_t i = 0u; i < sizeof(pins) / sizeof(pins[0]); ++i)
        {
            if(pins[i] < 0)
            {
                continue;
            }

            for(size_t j = i + 1u; j < sizeof(pins) / sizeof(pins[0]); ++j)
            {
                if(pins[i] == pins[j])
                {
                    fprintf(stderr, "Audio GPIO is assigned twice\n");

                    return false;
                }
            }

            for(size_t j = 0u; j < sizeof(gpio_values) / sizeof(gpio_values[0]); ++j)
            {
                if(pins[i] == gpio_values[j])
                {
                    fprintf(stderr, "Audio GPIO conflicts with display/touch\n");

                    return false;
                }
            }
        }
    }

    return true;
}

/// @brief Map a YAML device id onto its C enum literal.
/// @details Only the recognised generic and GUITION device ids have corresponding values in the
/// public display-profile type.
/// @param device_id Selected YAML device.id.
/// @return C enum name, or NULL if unknown.
static const char *device_model_enum(const char *device_id)
{
    if(strcmp(device_id, "guition_jc4827w543c") == 0)
    {
        return "KCT_DEVICE_CONFIGURATION_MODEL_GUITION_JC4827W543C";
    }

    if(strcmp(device_id, "waveshare_esp32_s3_touch_lcd_4b") == 0)
    {
        return "KCT_DEVICE_CONFIGURATION_MODEL_WAVESHARE_ESP32_S3_TOUCH_LCD_4B";
    }

    if(strcmp(device_id, "generic") == 0)
    {
        return "KCT_DEVICE_CONFIGURATION_MODEL_GENERIC";
    }

    return NULL;
}

/// @brief Map a YAML touch selection onto its C enum literal.
/// @details Unknown labels fall back to UNSUPPORTED, including for profiles that intentionally
/// disable runtime touch.
/// @param selection Configured touch.selection string.
/// @return A string containing the enum constant to emit.
static const char *touch_selection_enum(const char *selection)
{
    if(strcmp(selection, "none") == 0)
    {
        return "KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_NONE";
    }

    if(strcmp(selection, "automatic") == 0)
    {
        return "KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_AUTOMATIC";
    }

    if(strcmp(selection, "gt911") == 0)
    {
        return "KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_GT911";
    }

    if(strcmp(selection, "ft6336u") == 0)
    {
        return "KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_FT6336U";
    }

    if(strcmp(selection, "cst816s") == 0)
    {
        return "KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_CST816S";
    }

    if(strcmp(selection, "cst9220") == 0)
    {
        return "KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_CST9220";
    }

    if(strcmp(selection, "generic") == 0)
    {
        return "KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_GENERIC";
    }

    return "KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_UNSUPPORTED";
}

/// @brief Write a named string field in a generated C initializer.
/// @details Delegate quoting and escape handling to the shared YAML output helper.
/// @param output Generated C file.
/// @param member Public struct member name.
/// @param value String value to emit.
/// @return true if all writes succeed.
static bool emit_string_member(FILE *output, const char *member, const char *value)
{
    return fprintf(output, "    .%s = ", member) >= 0 &&
        kct_device_configuration_yaml_emit_c_string(output, value) &&
        fprintf(output, ",\n") >= 0;
}

/// @brief Write a typed integer initializer member.
/// @details Emit the specified cast and numeric value to preserve the receiving C field type.
/// @param output Generated C file.
/// @param member Public struct member name.
/// @param value Integer to emit.
/// @param type C type name to use in the cast.
/// @return true on success.
static bool emit_integer_member(FILE *output, const char *member, int value,
    const char *type)
{
    return fprintf(output, "    .%s = (%s)%d,\n", member, type, value) >= 0;
}

/// @brief Write a generated true or false initializer member.
/// @details Use C boolean literals rather than numeric YAML flags in the generated struct.
/// @param output Generated C file.
/// @param member Public struct member name.
/// @param value Boolean field value.
/// @return true on success.
static bool emit_boolean_member(FILE *output, const char *member, bool value)
{
    return fprintf(output, "    .%s = %s,\n", member, value ? "true" : "false") >= 0;
}

/// @brief Write the fully typed display/touch profile translation unit.
/// @details Open the destination, resolve enum constants and emit field initialisers. Remove
/// partial output on a write failure so later builds do not consume an incomplete profile.
/// @param output_path Destination generated C source.
/// @param config Validated display/touch profile values.
/// @return true when the generated file was completed and closed.
static bool generate_source(const char *output_path, const device_config *config)
{
    FILE *output = fopen(output_path, "w");
    if(output == NULL)
    {
        fprintf(stderr, "Could not create generated C source '%s'\n",
            output_path);

        return false;
    }

    const char *model_enum = device_model_enum(config->device_id);
    if(model_enum == NULL)
    {
        fprintf(stderr, "Unknown device id in YAML\n");
        fclose(output);

        return false;
    }

    const char *selection_enum = touch_selection_enum(config->touch_selection);
    bool success = true;

    // Short-circuit on the first failed write; the cleanup path removes the partial file rather
    // than leaving misleading generated sources.
    success = success && fprintf(output,
        "// Generated from a touch/display device YAML file. Do not edit.\n"
        "#include \""
        "kct_device_configuration_display_controller_boards_build_config.h"
        "\"\n\n"
        "const %s\n    %s = {\n",
    "kct_device_configuration_display_with_mcu_devices_build_configuration",
        "kct_device_configuration_display_with_mcu_devices_build_config") >= 0;
    success = success && emit_string_member(output, "device_id",
        config->device_id);
    success = success && emit_string_member(output, "device_name",
        config->device_name);
    success = success && emit_string_member(output, "manufacturer",
        config->manufacturer);
    success = success && emit_string_member(output, "model_name",
        config->device_model);
    success = success && emit_string_member(output, "hardware_revision",
        config->revision);
    success = success && emit_string_member(output, "microcontroller_chip",
        config->chip);
    success = success && emit_string_member(output, "microcontroller_module",
        config->module);
    success = success && emit_string_member(output, "display_controller_name",
        config->display_controller);
    success = success && emit_string_member(output, "display_interface",
        config->display_interface);
    success = success && emit_integer_member(output, "panel_width_pixels",
        config->display_width, "uint16_t");
    success = success && emit_integer_member(output, "panel_height_pixels",
        config->display_height, "uint16_t");
    success = success && emit_integer_member(output, "default_rotation",
        config->display_rotation, "uint16_t");
    success = success && emit_integer_member(output, "display_chip_select_gpio_number",
        config->display_chip_select, "gpio_num_t");
    success = success && emit_integer_member(output, "display_clock_gpio_number",
        config->display_clock, "gpio_num_t");
    success = success && emit_integer_member(output, "display_data_out_gpio_number",
        config->display_data_out, "gpio_num_t");
    success = success && emit_integer_member(output, "display_data_in_gpio_number",
        config->display_data_in, "gpio_num_t");
    success = success && emit_integer_member(output, "display_data_command_gpio_number",
        config->display_data_command, "gpio_num_t");
    success = success && emit_integer_member(output, "display_qspi_data2_gpio_number",
        config->display_data2, "gpio_num_t");
    success = success && emit_integer_member(output, "display_qspi_data3_gpio_number",
        config->display_data3, "gpio_num_t");
    success = success && emit_integer_member(output, "display_qspi_clock_frequency_hertz",
        config->display_qspi_clock, "uint32_t");
    success = success && emit_integer_member(output, "display_qspi_host",
        config->display_qspi_host, "uint8_t");
    success = success && emit_integer_member(output, "touch_i2c_port",
        config->touch_i2c_port, "uint8_t");
    success = success && emit_integer_member(output, "display_reset_gpio_number",
        config->display_reset, "gpio_num_t");
    success = success && emit_integer_member(output, "display_backlight_gpio_number",
        config->display_backlight, "gpio_num_t");
    success = success && emit_integer_member(output, "display_backlight_active_level",
        config->display_backlight_active_level, "uint8_t");
    success = success && emit_boolean_member(output, "display_color_inversion_enabled",
        config->display_color_inversion_enabled);
    success = success && emit_boolean_member(output, "display_gpio_mapping_complete",
        config->display_gpio_mapping_complete);
    // Only this exact board has its RGB timings and command table in C.
    const bool waveshare_rgb_ready =
        strcmp(config->device_id, "waveshare_esp32_s3_touch_lcd_4b") == 0 &&
        strcmp(config->display_controller, "ST7701S") == 0 &&
        strcmp(config->display_interface, "RGB") == 0;
    success = success && emit_boolean_member(output, "display_driver_supported", waveshare_rgb_ready ||
        kct_device_configuration_display_profile_is_ready(
        config->display_controller, config->display_interface));
    success = success && emit_string_member(output, "touch_controller_name",
        config->touch_controller);
    success = success && emit_string_member(output, "touch_technology",
        config->touch_technology);
    success = success && emit_string_member(output, "touch_interface",
        config->touch_interface);
    success = success && fprintf(output, "    .touch_selection = %s,\n", selection_enum) >= 0;
    success = success && emit_integer_member(output, "touch_i2c_address",
        config->touch_i2c_address, "int8_t");
    success = success && emit_integer_member(output, "touch_i2c_data_gpio_number",
        config->touch_i2c_sda, "gpio_num_t");
    success = success && emit_integer_member(output, "touch_i2c_clock_gpio_number",
        config->touch_i2c_scl, "gpio_num_t");
    success = success && emit_integer_member(output, "touch_reset_gpio_number",
        config->touch_reset, "gpio_num_t");
    success = success && emit_integer_member(output, "touch_interrupt_gpio_number",
        config->touch_interrupt, "gpio_num_t");
    const uint32_t touch_i2c_clock_hertz = config->touch_i2c_clock_khz * 1000u;
    success = success && fprintf(output, "    .touch_i2c_clock_frequency_hertz = UINT32_C(%" PRIu32 "),\n",
        touch_i2c_clock_hertz) >= 0;
    success = success && emit_boolean_member(output, "touch_runtime_supported",
        config->touch_runtime_supported);
    success = success && emit_boolean_member(output, "integrated_main_controller",
        config->integrated_controller);
    success = success && emit_string_member(output, "audio.interface_name",
        config->audio_interface);
    success = success && emit_string_member(output, "audio.codec_name",
        config->audio_codec);
    success = success && emit_integer_member(output, "audio.sample_rate_hertz",
        config->audio_sample_rate, "uint32_t");
    success = success && emit_integer_member(output, "audio.i2s_port",
        config->audio_i2s_port, "uint8_t");
    success = success && emit_integer_member(output, "audio.bits_per_sample",
        config->audio_bits_per_sample, "uint8_t");
    success = success && emit_integer_member(output, "audio.channels",
        config->audio_channels, "uint8_t");
    success = success && emit_integer_member(output, "audio.bit_clock_gpio_number",
        config->audio_bit_clock, "gpio_num_t");
    success = success && emit_integer_member(output, "audio.word_select_gpio_number",
        config->audio_word_select, "gpio_num_t");
    success = success && emit_integer_member(output, "audio.data_out_gpio_number",
        config->audio_data_out, "gpio_num_t");
    success = success && emit_integer_member(output, "audio.data_in_gpio_number",
        config->audio_data_in, "gpio_num_t");
    success = success && emit_integer_member(output, "audio.master_clock_gpio_number",
        config->audio_master_clock, "gpio_num_t");
    success = success && emit_integer_member(output, "audio.amplifier_enable_gpio_number",
        config->audio_amplifier_enable, "gpio_num_t");
    success = success && emit_integer_member(output, "audio.amplifier_enable_active_level",
        config->audio_amplifier_enable_active_level, "uint8_t");
    success = success && emit_boolean_member(output, "audio.output_enabled", config->audio_output_enabled);
    success = success && emit_boolean_member(output, "audio.input_enabled", config->audio_input_enabled);
    success = success && emit_string_member(output, "notes",
        config->notes_summary);
    success = success && fprintf(output, "    .device_model = %s\n};\n", model_enum) >= 0;

    return kct_device_configuration_yaml_finish_output(output, output_path, success);
}

/// @brief Run the display-with-MCU device profile generator.
/// @details Require exactly an input YAML path and output C path, validate the profile and return
/// a failing exit code on any error.
/// @param argument_count Command-line argument count.
/// @param arguments Program name, YAML path and generated source path.
/// @return EXIT_SUCCESS on success; EXIT_FAILURE on invalid input or output.
int main(int argument_count, char **arguments)
{
    if(argument_count != 3)
    {
        fprintf(stderr, "Usage: %s <device.yaml> <generated_config.c>\n", arguments[0]);

        return EXIT_FAILURE;
    }

    device_config config = {0};
    config.display_qspi_host = 1;
    if(!parse_config(arguments[1], &config))
    {
        return EXIT_FAILURE;
    }

    if(!generate_source(arguments[2], &config))
    {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

// End of file.
