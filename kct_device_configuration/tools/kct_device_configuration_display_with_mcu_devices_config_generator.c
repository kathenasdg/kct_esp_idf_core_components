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
} kct_display_profile_field;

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
    int display_colour_inversion_enabled;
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
} kct_display_profile_configuration;

_Static_assert(FIELD_COUNT < 64, "YAML field mask must fit uint64_t");

/// @brief Compute the seen-field bit for one YAML schema entry.
/// @details Each schema field has a unique enum index so duplicate and missing values can be checked with a 64-bit
/// bitset.
/// @param field Schema field identifier.
/// @return A mask with the field bit set.
static uint64_t kct_display_profile_generator_field_bit(kct_display_profile_field field)
{
    return UINT64_C(1) << field;
}

/// @brief Parse one field using the shared typed schema.
static bool kct_display_profile_generator_assign_field(void *context, const char *section, const char *key,
    const char *value)
{
    typedef kct_display_profile_configuration profile_type;
    static const kct_device_configuration_yaml_field kct_display_profile_field_descriptors[] =
    {
        {"device", "id", FIELD_DEVICE_ID, KCT_YAML_STRING, offsetof(profile_type, device_id), sizeof(((profile_type
            *)0)->device_id), 0L, 0L},
        {"device", "name", FIELD_DEVICE_NAME, KCT_YAML_STRING, offsetof(profile_type, device_name),
            sizeof(((profile_type *)0)->device_name), 0L, 0L},
        {"device", "manufacturer", FIELD_MANUFACTURER, KCT_YAML_STRING, offsetof(profile_type, manufacturer),
            sizeof(((profile_type *)0)->manufacturer), 0L, 0L},
        {"device", "model", FIELD_DEVICE_MODEL, KCT_YAML_STRING, offsetof(profile_type, device_model),
            sizeof(((profile_type *)0)->device_model), 0L, 0L},
        {"device", "revision", FIELD_REVISION, KCT_YAML_STRING, offsetof(profile_type, revision), sizeof(((profile_type
            *)0)->revision), 0L, 0L},
        {"device", "chip", FIELD_CHIP, KCT_YAML_STRING, offsetof(profile_type, chip), sizeof(((profile_type *)0)->chip),
            0L, 0L},
        {"device", "module", FIELD_MODULE, KCT_YAML_STRING, offsetof(profile_type, module), sizeof(((profile_type
            *)0)->module), 0L, 0L},
        {"device", "integrated_controller", FIELD_INTEGRATED_CONTROLLER, KCT_YAML_INTEGER, offsetof(profile_type,
            integrated_controller), 1u, -1L, 40000000L},
        {"display", "controller", FIELD_DISPLAY_CONTROLLER, KCT_YAML_STRING, offsetof(profile_type, display_controller),
            sizeof(((profile_type *)0)->display_controller), 0L, 0L},
        {"display", "interface", FIELD_DISPLAY_INTERFACE, KCT_YAML_STRING, offsetof(profile_type, display_interface),
            sizeof(((profile_type *)0)->display_interface), 0L, 0L},
        {"display", "width", FIELD_DISPLAY_WIDTH, KCT_YAML_INTEGER, offsetof(profile_type, display_width), 1u, -1L,
            40000000L},
        {"display", "height", FIELD_DISPLAY_HEIGHT, KCT_YAML_INTEGER, offsetof(profile_type, display_height), 1u, -1L,
            40000000L},
        {"display", "rotation", FIELD_DISPLAY_ROTATION, KCT_YAML_INTEGER, offsetof(profile_type, display_rotation), 1u,
            -1L, 40000000L},
        {"display", "chip_select_gpio", FIELD_DISPLAY_CHIP_SELECT, KCT_YAML_INTEGER, offsetof(profile_type,
            display_chip_select), 1u, -1L, 40000000L},
        {"display", "clock_gpio", FIELD_DISPLAY_CLOCK, KCT_YAML_INTEGER, offsetof(profile_type, display_clock), 1u, -1L,
            40000000L},
        {"display", "data_out_gpio", FIELD_DISPLAY_DATA_OUT, KCT_YAML_INTEGER, offsetof(profile_type, display_data_out),
            1u, -1L, 40000000L},
        {"display", "data_in_gpio", FIELD_DISPLAY_DATA_IN, KCT_YAML_INTEGER, offsetof(profile_type, display_data_in),
            1u, -1L, 40000000L},
        {"display", "data_command_gpio", FIELD_DISPLAY_DATA_COMMAND, KCT_YAML_INTEGER, offsetof(profile_type,
            display_data_command), 1u, -1L, 40000000L},
        {"display", "data2_gpio", FIELD_DISPLAY_DATA2, KCT_YAML_INTEGER, offsetof(profile_type, display_data2), 1u, -1L,
            40000000L},
        {"display", "data3_gpio", FIELD_DISPLAY_DATA3, KCT_YAML_INTEGER, offsetof(profile_type, display_data3), 1u, -1L,
            40000000L},
        {"display", "qspi_clock_hz", FIELD_DISPLAY_QSPI_CLOCK, KCT_YAML_INTEGER, offsetof(profile_type,
            display_qspi_clock), 1u, -1L, 40000000L},
        {"display", "qspi_host", FIELD_DISPLAY_QSPI_HOST, KCT_YAML_INTEGER, offsetof(profile_type, display_qspi_host),
            1u, -1L, 40000000L},
        {"touch", "i2c_port", FIELD_TOUCH_I2C_PORT, KCT_YAML_INTEGER, offsetof(profile_type, touch_i2c_port), 1u, -1L,
            40000000L},
        {"display", "reset_gpio", FIELD_DISPLAY_RESET, KCT_YAML_INTEGER, offsetof(profile_type, display_reset), 1u, -1L,
            40000000L},
        {"display", "backlight_gpio", FIELD_DISPLAY_BACKLIGHT, KCT_YAML_INTEGER, offsetof(profile_type,
            display_backlight), 1u, -1L, 40000000L},
        {"display", "backlight_active_level", FIELD_DISPLAY_BACKLIGHT_ACTIVE_LEVEL, KCT_YAML_INTEGER,
            offsetof(profile_type, display_backlight_active_level), 1u, -1L, 40000000L},
        {"display", "color_inversion_enabled", FIELD_DISPLAY_COLOR_INVERSION_ENABLED, KCT_YAML_INTEGER,
            offsetof(profile_type, display_colour_inversion_enabled), 1u, -1L, 40000000L},
        {"display", "gpio_mapping_complete", FIELD_DISPLAY_GPIO_MAPPING_COMPLETE, KCT_YAML_INTEGER,
            offsetof(profile_type, display_gpio_mapping_complete), 1u, -1L, 40000000L},
        {"touch", "controller", FIELD_TOUCH_CONTROLLER, KCT_YAML_STRING, offsetof(profile_type, touch_controller),
            sizeof(((profile_type *)0)->touch_controller), 0L, 0L},
        {"touch", "technology", FIELD_TOUCH_TECHNOLOGY, KCT_YAML_STRING, offsetof(profile_type, touch_technology),
            sizeof(((profile_type *)0)->touch_technology), 0L, 0L},
        {"touch", "interface", FIELD_TOUCH_INTERFACE, KCT_YAML_STRING, offsetof(profile_type, touch_interface),
            sizeof(((profile_type *)0)->touch_interface), 0L, 0L},
        {"touch", "selection", FIELD_TOUCH_SELECTION, KCT_YAML_STRING, offsetof(profile_type, touch_selection),
            sizeof(((profile_type *)0)->touch_selection), 0L, 0L},
        {"touch", "i2c_address", FIELD_TOUCH_I2C_ADDRESS, KCT_YAML_INTEGER, offsetof(profile_type, touch_i2c_address),
            1u, -1L, 40000000L},
        {"touch", "i2c_sda_gpio", FIELD_TOUCH_I2C_SDA, KCT_YAML_INTEGER, offsetof(profile_type, touch_i2c_sda), 1u, -1L,
            40000000L},
        {"touch", "i2c_scl_gpio", FIELD_TOUCH_I2C_SCL, KCT_YAML_INTEGER, offsetof(profile_type, touch_i2c_scl), 1u, -1L,
            40000000L},
        {"touch", "reset_gpio", FIELD_TOUCH_RESET, KCT_YAML_INTEGER, offsetof(profile_type, touch_reset), 1u, -1L,
            40000000L},
        {"touch", "interrupt_gpio", FIELD_TOUCH_INTERRUPT, KCT_YAML_INTEGER, offsetof(profile_type, touch_interrupt),
            1u, -1L, 40000000L},
        {"touch", "i2c_clock_khz", FIELD_TOUCH_I2C_CLOCK_KHZ, KCT_YAML_INTEGER, offsetof(profile_type,
            touch_i2c_clock_khz), 1u, -1L, 40000000L},
        {"touch", "runtime_supported", FIELD_TOUCH_RUNTIME_SUPPORTED, KCT_YAML_INTEGER, offsetof(profile_type,
            touch_runtime_supported), 1u, -1L, 40000000L},
        {"audio", "interface", FIELD_AUDIO_INTERFACE, KCT_YAML_STRING, offsetof(profile_type, audio_interface),
            sizeof(((profile_type *)0)->audio_interface), 0L, 0L},
        {"audio", "codec", FIELD_AUDIO_CODEC, KCT_YAML_STRING, offsetof(profile_type, audio_codec),
            sizeof(((profile_type *)0)->audio_codec), 0L, 0L},
        {"audio", "output_enabled", FIELD_AUDIO_OUTPUT_ENABLED, KCT_YAML_INTEGER, offsetof(profile_type,
            audio_output_enabled), 1u, -1L, 40000000L},
        {"audio", "input_enabled", FIELD_AUDIO_INPUT_ENABLED, KCT_YAML_INTEGER, offsetof(profile_type,
            audio_input_enabled), 1u, -1L, 40000000L},
        {"audio", "i2s_port", FIELD_AUDIO_I2S_PORT, KCT_YAML_INTEGER, offsetof(profile_type, audio_i2s_port), 1u, -1L,
            40000000L},
        {"audio", "sample_rate_hz", FIELD_AUDIO_SAMPLE_RATE, KCT_YAML_INTEGER, offsetof(profile_type,
            audio_sample_rate), 1u, -1L, 40000000L},
        {"audio", "bits_per_sample", FIELD_AUDIO_BITS_PER_SAMPLE, KCT_YAML_INTEGER, offsetof(profile_type,
            audio_bits_per_sample), 1u, -1L, 40000000L},
        {"audio", "channels", FIELD_AUDIO_CHANNELS, KCT_YAML_INTEGER, offsetof(profile_type, audio_channels), 1u, -1L,
            40000000L},
        {"audio", "bit_clock_gpio", FIELD_AUDIO_BIT_CLOCK, KCT_YAML_INTEGER, offsetof(profile_type, audio_bit_clock),
            1u, -1L, 40000000L},
        {"audio", "word_select_gpio", FIELD_AUDIO_WORD_SELECT, KCT_YAML_INTEGER, offsetof(profile_type,
            audio_word_select), 1u, -1L, 40000000L},
        {"audio", "data_out_gpio", FIELD_AUDIO_DATA_OUT, KCT_YAML_INTEGER, offsetof(profile_type, audio_data_out), 1u,
            -1L, 40000000L},
        {"audio", "data_in_gpio", FIELD_AUDIO_DATA_IN, KCT_YAML_INTEGER, offsetof(profile_type, audio_data_in), 1u, -1L,
            40000000L},
        {"audio", "master_clock_gpio", FIELD_AUDIO_MASTER_CLOCK, KCT_YAML_INTEGER, offsetof(profile_type,
            audio_master_clock), 1u, -1L, 40000000L},
        {"audio", "amplifier_enable_gpio", FIELD_AUDIO_AMPLIFIER_ENABLE, KCT_YAML_INTEGER, offsetof(profile_type,
            audio_amplifier_enable), 1u, -1L, 40000000L},
        {"audio", "amplifier_enable_active_level", FIELD_AUDIO_AMPLIFIER_ENABLE_ACTIVE_LEVEL, KCT_YAML_INTEGER,
            offsetof(profile_type, audio_amplifier_enable_active_level), 1u, -1L, 40000000L},
        {"notes", "summary", FIELD_NOTES_SUMMARY, KCT_YAML_STRING, offsetof(profile_type, notes_summary),
            sizeof(((profile_type *)0)->notes_summary), 0L, 0L},
    };

    kct_display_profile_configuration *configuration = context;
    return kct_device_configuration_yaml_assign_field(configuration, &configuration->seen_fields,
        kct_display_profile_field_descriptors,
        sizeof(kct_display_profile_field_descriptors) / sizeof(kct_display_profile_field_descriptors[0]), section, key,
        value, true);
}

/// @brief Check the general YAML GPIO number range.
/// @details An unassigned connection is -1; the generator permits 0–63 otherwise. Chip-specific reserved-pin checks
/// occur when profilesare validated.
/// @param gpio_number Configured GPIO value.
/// @return true for -1 or a number between 0 and 63.
static bool kct_display_profile_generator_valid_gpio(int gpio_number)
{
    return gpio_number >= -1 && gpio_number <= 63;
}

/// @brief Parse and validate a display/touch YAML device profile.
/// @details Check required fields and value ranges, the declared display-bus wiring, optional touch hardware and the
/// controller capability lists before generating firmware data.
/// @param path Selected input YAML file.
/// @param configuration Accumulator filled with validated data.
/// @return true when the complete profile passes generator checks.
static bool kct_display_profile_generator_parse_configuration(const char *path,
    kct_display_profile_configuration *configuration)
{
    kct_device_configuration_yaml_reader reader;

    if(!kct_device_configuration_yaml_open(&reader, path, TEXT_CAPACITY))
    {
        return false;
    }

    memset(configuration, 0, sizeof(*configuration));
    configuration->display_data2 = -1;
    configuration->display_data3 = -1;
    // Older profiles without an audio section stay safely disabled.
    strcpy(configuration->audio_interface, "none");
    strcpy(configuration->audio_codec, "none");
    configuration->audio_bit_clock = -1;
    configuration->audio_word_select = -1;
    configuration->audio_data_out = -1;
    configuration->audio_data_in = -1;
    configuration->audio_master_clock = -1;
    configuration->audio_amplifier_enable = -1;
    configuration->audio_amplifier_enable_active_level = 1;

    // QSPI-specific pins and clock are optional at the general schema level; additional checks require them when a full
    // QSPI map is declared.
    const uint64_t required_fields = ((UINT64_C(1) << FIELD_COUNT) - UINT64_C(1)) &
        ~(kct_display_profile_generator_field_bit(FIELD_DISPLAY_DATA2) |
            kct_display_profile_generator_field_bit(FIELD_DISPLAY_DATA3) |
            kct_display_profile_generator_field_bit(FIELD_DISPLAY_QSPI_CLOCK) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_INTERFACE) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_CODEC) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_OUTPUT_ENABLED) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_INPUT_ENABLED) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_I2S_PORT) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_SAMPLE_RATE) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_BITS_PER_SAMPLE) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_CHANNELS) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_BIT_CLOCK) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_WORD_SELECT) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_DATA_OUT) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_DATA_IN) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_MASTER_CLOCK) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_AMPLIFIER_ENABLE) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_AMPLIFIER_ENABLE_ACTIVE_LEVEL));

    bool success =
        kct_device_configuration_yaml_read_fields(&reader, configuration, kct_display_profile_generator_assign_field);
    if(success && (configuration->seen_fields & required_fields) != required_fields)
    {
        fprintf(stderr, "YAML configuration is incomplete (seen 0x%" PRIx64 ", required 0x%" PRIx64 ")\n",
            configuration->seen_fields, required_fields);
        success = false;
    }

    if(!success)
    {
        return false;
    }

    if(configuration->device_id[0] == '\0' || configuration->device_name[0] == '\0' || configuration->chip[0] == '\0' ||
        configuration->display_controller[0] == '\0' || configuration->touch_controller[0] == '\0')
    {
        fprintf(stderr,
            "device.id/name/chip and display/touch controller names "
            "must be set\n");

        return false;
    }

    if(strcmp(configuration->chip, "any") != 0 && strcmp(configuration->chip, "ESP32-S3") != 0)
    {
        fprintf(stderr, "Unsupported device.chip '%s' (supported: any, ESP32-S3)\n", configuration->chip);

        return false;
    }

    if(configuration->integrated_controller < 0 || configuration->integrated_controller > 1 ||
        configuration->display_gpio_mapping_complete < 0 || configuration->display_gpio_mapping_complete > 1 ||
        configuration->touch_runtime_supported < 0 || configuration->touch_runtime_supported > 1 ||
        configuration->display_colour_inversion_enabled < 0 || configuration->display_colour_inversion_enabled > 1 ||
        configuration->display_backlight_active_level < 0 || configuration->display_backlight_active_level > 1)
    {
        fprintf(stderr, "Boolean YAML fields and display.backlight_active_level must be 0 or 1\n");

        return false;
    }

    int gpio_values[13];
    gpio_values[0] = configuration->display_chip_select;
    gpio_values[1] = configuration->display_clock;
    gpio_values[2] = configuration->display_data_out;
    gpio_values[3] = configuration->display_data_in;
    gpio_values[4] = configuration->display_data_command;
    gpio_values[5] = configuration->display_reset;
    gpio_values[6] = configuration->display_backlight;
    gpio_values[7] = configuration->touch_i2c_sda;
    gpio_values[8] = configuration->touch_i2c_scl;
    gpio_values[9] = configuration->touch_reset;
    gpio_values[10] = configuration->touch_interrupt;
    gpio_values[11] = configuration->display_data2;
    gpio_values[12] = configuration->display_data3;

    if(configuration->display_width < 0 || configuration->display_width > 4096 || configuration->display_height < 0 ||
        configuration->display_height > 4096 ||
        (configuration->display_rotation != 0 && configuration->display_rotation != 90 &&
            configuration->display_rotation != 180 && configuration->display_rotation != 270))
    {
        fprintf(stderr, "Invalid display geometry or rotation\n");

        return false;
    }

    for(size_t gpio_index = 0u; gpio_index < sizeof(gpio_values) / sizeof(gpio_values[0]); gpio_index++)
    {
        if(!kct_display_profile_generator_valid_gpio(gpio_values[gpio_index]))
        {
            fprintf(stderr, "GPIO assignments must be -1 or in the range 0..63\n");

            return false;
        }
    }

    if(configuration->touch_i2c_address < -1 || configuration->touch_i2c_address > 127 ||
        configuration->touch_i2c_clock_khz < 0 || configuration->touch_i2c_clock_khz > 1000)
    {
        fprintf(stderr, "Invalid touch I2C address or clock frequency\n");

        return false;
    }

    if(strcmp(configuration->display_controller, "unknown") != 0 &&
        kct_device_configuration_find_display_capability(configuration->display_controller) == NULL)
    {
        fprintf(stderr, "Unsupported display.controller '%s'\n", configuration->display_controller);

        return false;
    }

    if(strcmp(configuration->touch_selection, "none") != 0 &&
        strcmp(configuration->touch_selection, "automatic") != 0 &&
        strcmp(configuration->touch_selection, "gt911") != 0 &&
        strcmp(configuration->touch_selection, "ft6336u") != 0 &&
        strcmp(configuration->touch_selection, "cst816s") != 0 &&
        strcmp(configuration->touch_selection, "cst9220") != 0 &&
        strcmp(configuration->touch_selection, "generic") != 0 &&
        strcmp(configuration->touch_selection, "unsupported") != 0)
    {
        fprintf(stderr, "Unsupported touch.selection '%s'\n", configuration->touch_selection);

        return false;
    }

    if(configuration->display_qspi_host != 1 && configuration->display_qspi_host != 2)
    {
        fprintf(stderr, "display.qspi_host must be 1 (SPI2) or 2 (SPI3)\n");

        return false;
    }

    if(configuration->touch_i2c_port < 0 || configuration->touch_i2c_port > 1)
    {
        fprintf(stderr, "touch.i2c_port must be 0 or 1\n");

        return false;
    }

    if(configuration->display_qspi_clock < 0 || configuration->display_qspi_clock > 40000000)
    {
        fprintf(stderr, "Invalid display.qspi_clock_hz (expected 0..40000000)\n");

        return false;
    }

    // Strict bus-wiring checks apply only when the profile declares a complete map; a generic/unwired template remains
    // representable.
    if(configuration->display_gpio_mapping_complete != 0)
    {
        const bool quad = strcmp(configuration->display_interface, "QSPI") == 0;
        int used_display_pins[8];
        size_t count = 0u;
        used_display_pins[count++] = configuration->display_chip_select;
        used_display_pins[count++] = configuration->display_clock;
        used_display_pins[count++] = configuration->display_data_out;
        if(quad)
        {
            if(!kct_device_configuration_display_yaml_supports_interface(configuration->display_controller,
                    configuration->display_interface) ||
                configuration->display_qspi_clock < 1000000 || configuration->display_data_command != -1)
            {
                fprintf(stderr, "QSPI requires a supported controller, >=1 MHz and no D/C GPIO\n");

                return false;
            }
            used_display_pins[count++] = configuration->display_data_in;
            used_display_pins[count++] = configuration->display_data2;
            used_display_pins[count++] = configuration->display_data3;
        }
        else if((strcmp(configuration->display_interface, "SPI") == 0 ||
                    strcmp(configuration->display_interface, "SPI4") == 0) &&
            kct_device_configuration_display_yaml_supports_interface(configuration->display_controller,
                configuration->display_interface))
        {
            if(strcmp(configuration->display_interface, "SPI4") == 0 &&
                (configuration->display_qspi_clock < 1000000 ||
                    strcmp(configuration->display_controller, "ST7796S") != 0))
            {
                fprintf(stderr, "SPI4 requires ST7796S and a clock of >=1 MHz\n");

                return false;
            }
            used_display_pins[count++] = configuration->display_data_command;
        }
        else if(strcmp(configuration->display_interface, "RGB") == 0 &&
            strcmp(configuration->device_id, "waveshare_esp32_s3_touch_lcd_4b") == 0 &&
            strcmp(configuration->display_controller, "ST7701S") == 0 && configuration->display_chip_select == 0 &&
            configuration->display_clock == 2 && configuration->display_data_out == 1 &&
            configuration->display_data_command == -1)
        {
            // Pins 0, 2, 1 belong to the TCA9554, not to the MCU.
            // RGB timing and MCU GPIOs are held in the board driver.
        }
        else
        {
            fprintf(stderr, "Unsupported or incomplete display bus wiring\n");

            return false;
        }

        if(configuration->display_reset >= 0)
        {
            used_display_pins[count++] = configuration->display_reset;
        }

        if(configuration->display_backlight >= 0)
        {
            used_display_pins[count++] = configuration->display_backlight;
        }

        for(size_t index = 0u; index < count; index++)
        {
            if(used_display_pins[index] < 0)
            {
                fprintf(stderr, "Complete display map has missing bus GPIO\n");
                return false;
            }

            for(size_t other_index = index + 1u; other_index < count; other_index++)
            {
                if(used_display_pins[index] == used_display_pins[other_index])
                {
                    fprintf(stderr, "Complete display map reuses a GPIO\n");

                    return false;
                }
            }
        }
    }

    // An active touch driver needs real I2C pins, a valid address and a selection which identifies the declared
    // controller.
    if(configuration->touch_runtime_supported != 0)
    {
        const kct_device_configuration_touch_capability *touch =
            kct_device_configuration_find_touch_capability(configuration->touch_controller);

        if(touch == NULL || strcmp(configuration->touch_interface, "I2C") != 0 ||
            configuration->touch_i2c_address < 0 || configuration->touch_i2c_sda < 0 ||
            configuration->touch_i2c_scl < 0 || configuration->touch_i2c_clock_khz == 0 ||
            !kct_device_configuration_touch_selection_matches(configuration->touch_selection,
                configuration->touch_controller) ||
            !kct_device_configuration_touch_address_is_valid(configuration->touch_controller,
                configuration->touch_i2c_address))
        {
            fprintf(stderr, "Runtime touch requires a matching I2C controller, address and pins\n");

            return false;
        }
    }

    // New YAML files must specify a coherent, correctly wired audio bus. An omitted audio section is kept disabled for
    // older device files.
    const bool audio_active = configuration->audio_output_enabled != 0 || configuration->audio_input_enabled != 0;

    if((configuration->audio_output_enabled != 0 && configuration->audio_output_enabled != 1) ||
        (configuration->audio_input_enabled != 0 && configuration->audio_input_enabled != 1) ||
        (configuration->audio_amplifier_enable_active_level != 0 &&
            configuration->audio_amplifier_enable_active_level != 1) ||
        (strcmp(configuration->audio_interface, "none") != 0 && strcmp(configuration->audio_interface, "I2S") != 0) ||
        (audio_active != (strcmp(configuration->audio_interface, "I2S") == 0)))
    {
        fprintf(stderr, "Invalid audio interface or enable flags\n");

        return false;
    }

    if(strcmp(configuration->audio_codec, "none") != 0 && strcmp(configuration->audio_codec, "ES8311") != 0)
    {
        fprintf(stderr, "Unsupported audio.codec name\n");

        return false;
    }

    if(audio_active)
    {
        const uint64_t audio_required = kct_display_profile_generator_field_bit(FIELD_AUDIO_INTERFACE) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_OUTPUT_ENABLED) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_INPUT_ENABLED) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_I2S_PORT) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_SAMPLE_RATE) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_BITS_PER_SAMPLE) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_CHANNELS) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_BIT_CLOCK) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_WORD_SELECT) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_DATA_OUT) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_DATA_IN) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_MASTER_CLOCK) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_AMPLIFIER_ENABLE) |
            kct_display_profile_generator_field_bit(FIELD_AUDIO_AMPLIFIER_ENABLE_ACTIVE_LEVEL);

        if((configuration->seen_fields & audio_required) != audio_required || configuration->audio_i2s_port < 0 ||
            configuration->audio_i2s_port > 1 || configuration->audio_sample_rate < 8000 ||
            configuration->audio_sample_rate > 96000 ||
            (configuration->audio_bits_per_sample != 16 && configuration->audio_bits_per_sample != 32) ||
            (configuration->audio_channels != 1 && configuration->audio_channels != 2) ||
            !kct_display_profile_generator_valid_gpio(configuration->audio_bit_clock) ||
            !kct_display_profile_generator_valid_gpio(configuration->audio_word_select) ||
            !kct_display_profile_generator_valid_gpio(configuration->audio_data_out) ||
            !kct_display_profile_generator_valid_gpio(configuration->audio_data_in) ||
            !kct_display_profile_generator_valid_gpio(configuration->audio_master_clock) ||
            !kct_display_profile_generator_valid_gpio(configuration->audio_amplifier_enable) ||
            configuration->audio_bit_clock < 0 || configuration->audio_word_select < 0 ||
            (configuration->audio_output_enabled && configuration->audio_data_out < 0) ||
            (configuration->audio_input_enabled && configuration->audio_data_in < 0) ||
            (!configuration->audio_output_enabled && configuration->audio_data_out >= 0) ||
            (!configuration->audio_input_enabled && configuration->audio_data_in >= 0) ||
            (!configuration->audio_output_enabled && configuration->audio_amplifier_enable >= 0))
        {
            fprintf(stderr, "Invalid I2S audio configuration or wiring\n");

            return false;
        }

        const int pins[] =
        {
            configuration->audio_bit_clock,
            configuration->audio_word_select,
            configuration->audio_data_out,
            configuration->audio_data_in,
            configuration->audio_master_clock,
            configuration->audio_amplifier_enable
        };

        for(size_t index = 0u; index < sizeof(pins) / sizeof(pins[0]); ++index)
        {
            if(pins[index] < 0)
            {
                continue;
            }

            for(size_t other_index = index + 1u; other_index < sizeof(pins) / sizeof(pins[0]); ++other_index)
            {
                if(pins[index] == pins[other_index])
                {
                    fprintf(stderr, "Audio GPIO is assigned twice\n");

                    return false;
                }
            }

            for(size_t other_index = 0u; other_index < sizeof(gpio_values) / sizeof(gpio_values[0]); ++other_index)
            {
                if(pins[index] == gpio_values[other_index])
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
/// @details Only the recognised generic and GUITION device ids have corresponding values in the public display-profile
/// type.
/// @param device_id Selected YAML device.id.
/// @return C enum name, or NULL if unknown.
static const char *kct_display_profile_generator_device_model_enum(const char *device_id)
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
/// @details Unknown labels fall back to UNSUPPORTED, including for profiles that intentionally disable runtime touch.
/// @param selection Configured touch.selection string.
/// @return A string containing the enum constant to emit.
static const char *kct_display_profile_generator_touch_selection_enum(const char *selection)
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
static bool kct_display_profile_generator_emit_string_member(FILE *output, const char *member, const char *value)
{
    return fprintf(output, "    .%s = ", member) >= 0 && kct_device_configuration_yaml_emit_c_string(output, value) &&
        fprintf(output, ",\n") >= 0;
}

/// @brief Write a typed integer initializer member.
/// @details Emit the specified cast and numeric value to preserve the receiving C field type.
/// @param output Generated C file.
/// @param member Public struct member name.
/// @param value Integer to emit.
/// @param type C type name to use in the cast.
/// @return true on success.
static bool kct_display_profile_generator_emit_integer_member(FILE *output, const char *member, int value,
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
static bool kct_display_profile_generator_emit_boolean_member(FILE *output, const char *member, bool value)
{
    return fprintf(output, "    .%s = %s,\n", member, value ? "true" : "false") >= 0;
}

/// @brief Write the fully typed display/touch profile translation unit.
/// @details Open the destination, resolve enum constants and emit field initialisers. Remove partial output on a write
/// failure so later builds do not consume an incomplete profile.
/// @param output_path Destination generated C source.
/// @param configuration Validated display/touch profile values.
/// @return true when the generated file was completed and closed.
static bool kct_display_profile_generator_generate_source(const char *output_path,
    const kct_display_profile_configuration *configuration)
{
    FILE *output = fopen(output_path, "w");
    if(output == NULL)
    {
        fprintf(stderr, "Could not create generated C source '%s'\n", output_path);

        return false;
    }

    const char *model_enum = kct_display_profile_generator_device_model_enum(configuration->device_id);
    if(model_enum == NULL)
    {
        fprintf(stderr, "Unknown device id in YAML\n");
        fclose(output);

        return false;
    }

    const char *selection_enum = kct_display_profile_generator_touch_selection_enum(configuration->touch_selection);
    bool success = true;

    // Short-circuit on the first failed write; the cleanup path removes the partial file rather than leaving misleading
    // generated sources.
    success = success &&
        fprintf(output,
            "// Generated from a touch/display device YAML file. Do not edit.\n"
            "#include \""
            "kct_device_configuration_display_with_mcu_devices_build_config.h"
            "\"\n\n"
            "const %s *\n%s(void)\n{\n    static const %s profile =\n    {\n",
            "kct_device_configuration_display_with_mcu_devices_build_configuration",
            "kct_device_configuration_get_display_with_mcu_devices_build_profile",
            "kct_device_configuration_display_with_mcu_devices_build_configuration") >= 0;
    success =
        success && kct_display_profile_generator_emit_string_member(output, "device_id", configuration->device_id);
    success =
        success && kct_display_profile_generator_emit_string_member(output, "device_name", configuration->device_name);
    success = success &&
        kct_display_profile_generator_emit_string_member(output, "manufacturer", configuration->manufacturer);
    success =
        success && kct_display_profile_generator_emit_string_member(output, "model_name", configuration->device_model);
    success = success &&
        kct_display_profile_generator_emit_string_member(output, "hardware_revision", configuration->revision);
    success = success &&
        kct_display_profile_generator_emit_string_member(output, "microcontroller_chip", configuration->chip);
    success = success &&
        kct_display_profile_generator_emit_string_member(output, "microcontroller_module", configuration->module);
    success = success &&
        kct_display_profile_generator_emit_string_member(output, "display_controller_name",
            configuration->display_controller);
    success = success &&
        kct_display_profile_generator_emit_string_member(output, "display_interface", configuration->display_interface);
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "panel_width_pixels", configuration->display_width,
            "uint16_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "panel_height_pixels", configuration->display_height,
            "uint16_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "default_rotation", configuration->display_rotation,
            "uint16_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "display_chip_select_gpio_number",
            configuration->display_chip_select, "gpio_num_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "display_clock_gpio_number",
            configuration->display_clock, "gpio_num_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "display_data_out_gpio_number",
            configuration->display_data_out, "gpio_num_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "display_data_in_gpio_number",
            configuration->display_data_in, "gpio_num_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "display_data_command_gpio_number",
            configuration->display_data_command, "gpio_num_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "display_qspi_data2_gpio_number",
            configuration->display_data2, "gpio_num_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "display_qspi_data3_gpio_number",
            configuration->display_data3, "gpio_num_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "display_qspi_clock_frequency_hertz",
            configuration->display_qspi_clock, "uint32_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "display_qspi_host", configuration->display_qspi_host,
            "uint8_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "touch_i2c_port", configuration->touch_i2c_port,
            "uint8_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "display_reset_gpio_number",
            configuration->display_reset, "gpio_num_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "display_backlight_gpio_number",
            configuration->display_backlight, "gpio_num_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "display_backlight_active_level",
            configuration->display_backlight_active_level, "uint8_t");
    success = success &&
        kct_display_profile_generator_emit_boolean_member(output, "display_colour_inversion_enabled",
            configuration->display_colour_inversion_enabled);
    success = success &&
        kct_display_profile_generator_emit_boolean_member(output, "display_gpio_mapping_complete",
            configuration->display_gpio_mapping_complete);
    // Only this exact board has its RGB timings and command table in C.
    const bool waveshare_rgb_ready = strcmp(configuration->device_id, "waveshare_esp32_s3_touch_lcd_4b") == 0 &&
        strcmp(configuration->display_controller, "ST7701S") == 0 &&
        strcmp(configuration->display_interface, "RGB") == 0;
    success = success &&
        kct_display_profile_generator_emit_boolean_member(output, "display_driver_supported",
            waveshare_rgb_ready ||
                kct_device_configuration_display_profile_is_ready(configuration->display_controller,
                    configuration->display_interface));
    success = success &&
        kct_display_profile_generator_emit_string_member(output, "touch_controller_name",
            configuration->touch_controller);
    success = success &&
        kct_display_profile_generator_emit_string_member(output, "touch_technology", configuration->touch_technology);
    success = success &&
        kct_display_profile_generator_emit_string_member(output, "touch_interface", configuration->touch_interface);
    success = success && fprintf(output, "    .touch_selection = %s,\n", selection_enum) >= 0;
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "touch_i2c_address", configuration->touch_i2c_address,
            "int8_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "touch_i2c_data_gpio_number",
            configuration->touch_i2c_sda, "gpio_num_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "touch_i2c_clock_gpio_number",
            configuration->touch_i2c_scl, "gpio_num_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "touch_reset_gpio_number", configuration->touch_reset,
            "gpio_num_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "touch_interrupt_gpio_number",
            configuration->touch_interrupt, "gpio_num_t");
    const uint32_t touch_i2c_clock_hertz = configuration->touch_i2c_clock_khz * 1000u;
    success = success &&
        fprintf(output, "    .touch_i2c_clock_frequency_hertz = UINT32_C(%" PRIu32 "),\n", touch_i2c_clock_hertz) >= 0;
    success = success &&
        kct_display_profile_generator_emit_boolean_member(output, "touch_runtime_supported",
            configuration->touch_runtime_supported);
    success = success &&
        kct_display_profile_generator_emit_boolean_member(output, "integrated_main_controller",
            configuration->integrated_controller);
    success = success &&
        kct_display_profile_generator_emit_string_member(output, "audio.interface_name",
            configuration->audio_interface);
    success = success &&
        kct_display_profile_generator_emit_string_member(output, "audio.codec_name", configuration->audio_codec);
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "audio.sample_rate_hertz",
            configuration->audio_sample_rate, "uint32_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "audio.i2s_port", configuration->audio_i2s_port,
            "uint8_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "audio.bits_per_sample",
            configuration->audio_bits_per_sample, "uint8_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "audio.channels", configuration->audio_channels,
            "uint8_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "audio.bit_clock_gpio_number",
            configuration->audio_bit_clock, "gpio_num_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "audio.word_select_gpio_number",
            configuration->audio_word_select, "gpio_num_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "audio.data_out_gpio_number",
            configuration->audio_data_out, "gpio_num_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "audio.data_in_gpio_number",
            configuration->audio_data_in, "gpio_num_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "audio.master_clock_gpio_number",
            configuration->audio_master_clock, "gpio_num_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "audio.amplifier_enable_gpio_number",
            configuration->audio_amplifier_enable, "gpio_num_t");
    success = success &&
        kct_display_profile_generator_emit_integer_member(output, "audio.amplifier_enable_active_level",
            configuration->audio_amplifier_enable_active_level, "uint8_t");
    success = success &&
        kct_display_profile_generator_emit_boolean_member(output, "audio.output_enabled",
            configuration->audio_output_enabled);
    success = success &&
        kct_display_profile_generator_emit_boolean_member(output, "audio.input_enabled",
            configuration->audio_input_enabled);
    success =
        success && kct_display_profile_generator_emit_string_member(output, "notes", configuration->notes_summary);
    success = success && fprintf(output, "    .device_model = %s\n    };\n    return &profile;\n}\n", model_enum) >= 0;

    return kct_device_configuration_yaml_finish_output(output, output_path, success);
}

/// @brief Run the display-with-MCU device profile generator.
/// @details Require exactly an input YAML path and output C path, validate the profile and return a failing exit code
/// on any error.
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

    kct_display_profile_configuration configuration = {0};
    configuration.display_qspi_host = 1;
    if(!kct_display_profile_generator_parse_configuration(arguments[1], &configuration))
    {
        return EXIT_FAILURE;
    }

    if(!kct_display_profile_generator_generate_source(arguments[2], &configuration))
    {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

// End of file.
