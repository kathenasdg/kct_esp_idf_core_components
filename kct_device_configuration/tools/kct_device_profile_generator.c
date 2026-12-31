///
/// @file kct_device_profile_generator.c
///
/// @brief Read one board description and emit both immutable firmware views.
///
/// License: GPL-3.0-or-later
///

#include <stdlib.h>
#include <string.h>

#include "kct_device_profile_generator.h"

static bool kct_profile_has_section(const kct_device_configuration_yaml_reader *reader, const char *name)
{
    for(size_t i = 0; i < reader->section_count; ++i)
    {
        if(strcmp(reader->section_names[i], name) == 0)
        {
            return true;
        }
    }

    return false;
}

/// @brief An absent peripheral is disabled. A partial description is a build error.
static bool kct_profile_complete(const kct_device_configuration_yaml_reader *reader,
    const kct_device_configuration_yaml_field *fields, size_t count, uint64_t seen)
{
    for(size_t i = 0; i < count; ++i)
    {
        const char *section = fields[i].section;
        const char *key = fields[i].key;
        if(seen & (UINT64_C(1) << fields[i].field))
        {
            continue;
        }

        if(strcmp(section, "device") != 0 && strcmp(section, "pins") != 0 && strcmp(section, "fixed_gpio") != 0 &&
            strcmp(section, "requirements") != 0 && strcmp(section, "wireless") != 0 &&
            !kct_profile_has_section(reader, section))
        {
            continue;
        }

        if((strcmp(section, "audio") == 0 && strcmp(key, "codec") == 0) ||
            (strcmp(section, "display") == 0 && (strcmp(key, "data2_gpio") == 0 ||
                strcmp(key, "data3_gpio") == 0 || strcmp(key, "qspi_clock_hz") == 0)))
        {
            continue;
        }

        fprintf(stderr, "%s: missing %s.%s\n", reader->path, section, key);
        return false;
    }

    return true;
}

static bool kct_profile_read_device(const char *path, kct_mcu_profile_configuration *board,
    kct_display_profile_configuration *panel)
{
    kct_device_configuration_yaml_reader reader;
    if(!kct_device_configuration_yaml_open(&reader, path, KCT_DEVICE_CONFIGURATION_YAML_SECTION_CAPACITY))
    {
        return false;
    }

    size_t board_count, panel_count;
    const kct_device_configuration_yaml_field *board_fields = kct_mcu_profile_generator_fields(&board_count);
    const kct_device_configuration_yaml_field *panel_fields = kct_display_profile_generator_fields(&panel_count);
    kct_device_configuration_yaml_entry entry;
    size_t populated = 0;
    while(kct_device_configuration_yaml_next(&reader, &entry))
    {
        if(reader.section_count > populated + 1u)
        {
            break;
        }
        populated = reader.section_count;
        const bool peripheral = strcmp(entry.section, "display") == 0 || strcmp(entry.section, "touch") == 0 ||
            strcmp(entry.section, "audio") == 0 || strcmp(entry.section, "notes") == 0;

        if((!peripheral && !kct_device_configuration_yaml_assign_field(board, &board->seen_fields, board_fields,
                board_count, entry.section, entry.key, entry.value, false)) ||
            (peripheral && !kct_device_configuration_yaml_assign_field(panel, &panel->seen_fields,
                panel_fields, panel_count, entry.section, entry.key, entry.value, true)))
        {
            kct_device_configuration_yaml_invalid_entry(&reader);
            break;
        }
    }

    if(populated != reader.section_count)
    {
        fprintf(stderr, "%s: empty section '%s'\n", path, reader.section_names[populated]);
        reader.valid = false;
    }

    if(!kct_device_configuration_yaml_close(&reader) ||
        !kct_profile_complete(&reader, board_fields, board_count, board->seen_fields) ||
        !kct_profile_complete(&reader, panel_fields, panel_count, panel->seen_fields))
    {
        return false;
    }

    panel->integrated_controller = kct_profile_has_section(&reader, "display");
    panel->display_gpio_mapping_complete = panel->integrated_controller;
    panel->touch_runtime_supported = kct_profile_has_section(&reader, "touch");
    panel->audio_output_enabled = panel->audio_data_out >= 0;
    panel->audio_input_enabled = panel->audio_data_in >= 0;
    if(panel->touch_runtime_supported && !panel->integrated_controller)
    {
        fprintf(stderr, "touch requires display geometry\n");
        return false;
    }
    if(kct_profile_has_section(&reader, "audio") && !panel->audio_output_enabled && !panel->audio_input_enabled)
    {
        fprintf(stderr, "audio requires a connected input or output data pin\n");
        return false;
    }

    if(kct_profile_has_section(&reader, "storage") && strcmp(board->sd_card_spi_host, "none") == 0)
    {
        fprintf(stderr, "storage requires an SD SPI host. Omit storage for a board without a slot.\n");
        return false;
    }

    return kct_mcu_profile_generator_validate(board) && kct_display_profile_generator_validate(panel);
}

int main(int argc, char **argv)
{
    if(argc != 4)
    {
        fprintf(stderr, "Usage: %s <profile-id> <device.yaml> <generated.c>\n", argv[0]);
        return EXIT_FAILURE;
    }

    // GPIO zero is a real pin. Unwired peripherals must explicitly use the disconnected sentinel.
    kct_mcu_profile_configuration board =
    {
        .sd_card_spi_host = "none",
        .fixed_gpio = {-1, -1, -1, -1, -1, -1, -1, -1}
    };
    kct_display_profile_configuration panel =
    {
        .board = &board,
        .display_controller = "unknown", .display_interface = "unknown",
        .display_chip_select = -1, .display_clock = -1, .display_data_out = -1, .display_data_in = -1,
        .display_data_command = -1, .display_data2 = -1, .display_data3 = -1, .display_reset = -1,
        .display_backlight = -1, .display_backlight_active_level = 1, .display_qspi_host = 1,
        .touch_controller = "unknown", .touch_technology = "unknown", .touch_interface = "unknown",
        .touch_selection = "none", .touch_i2c_address = -1, .touch_i2c_sda = -1, .touch_i2c_scl = -1,
        .touch_reset = -1, .touch_interrupt = -1,
        .audio_interface = "none", .audio_codec = "none", .audio_bit_clock = -1, .audio_word_select = -1,
        .audio_data_out = -1, .audio_data_in = -1, .audio_master_clock = -1, .audio_amplifier_enable = -1,
        .audio_amplifier_enable_active_level = 1
    };

    if(!kct_profile_read_device(argv[2], &board, &panel))
    {
        return EXIT_FAILURE;
    }
    if(strcmp(board.device_id, argv[1]) != 0)
    {
        fprintf(stderr, "%s: device.id '%s' does not match selected profile '%s'\n", argv[2], board.device_id, argv[1]);
        return EXIT_FAILURE;
    }

    FILE *output = fopen(argv[3], "w");
    if(output == NULL)
    {
        perror(argv[3]);
        return EXIT_FAILURE;
    }

    const bool written = kct_display_profile_generator_write(output, &panel) &&
        kct_mcu_profile_generator_write(output, &board);
    return kct_device_configuration_yaml_finish_output(output, argv[3], written) ? EXIT_SUCCESS : EXIT_FAILURE;
}

// End of file.
