///
/// @file kct_device_configuration_mcu_development_devices_config_generator.c
///
/// @brief Convert MCU development device YAML profiles into C configuration.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "kct_device_configuration_yaml_common.h"

/// @brief Maximum length of an MCU-board YAML scalar in this generator.
enum
{
    TEXT_CAPACITY = 160
};

/// @brief Unique index of each required MCU-board YAML field.
/// @details The complete mask can therefore detect missing and repeated keys.
typedef enum
{
    FIELD_DEVICE_ID = 0,
    FIELD_DEVICE_NAME,
    FIELD_MANUFACTURER,
    FIELD_DEVICE_MODEL,
    FIELD_REVISION,
    FIELD_CHIP,
    FIELD_MODULE,
    FIELD_PROFILE,
    FIELD_DIGITAL,
    FIELD_ANALOG,
    FIELD_I2C_SDA,
    FIELD_I2C_SCL,
    FIELD_SPI_CS,
    FIELD_SPI_SCK,
    FIELD_SPI_MOSI,
    FIELD_SPI_MISO,
    FIELD_UART_TX,
    FIELD_UART_RX,
    FIELD_ONBOARD_LED,
    FIELD_RGB_LED_DATA,
    FIELD_CURRENT_SENSE_OUTPUT,
    FIELD_SD_CARD_SPI_HOST,
    FIELD_SD_CARD_CHIP_SELECT,
    FIELD_SD_CARD_COMMAND,
    FIELD_SD_CARD_CLOCK,
    FIELD_SD_CARD_DATA_ZERO,
    FIELD_USB_DATA_PLUS,
    FIELD_USB_DATA_MINUS,
    FIELD_MINIMUM_FLASH_BYTES,
    FIELD_MINIMUM_ACCESSIBLE_PSRAM_BYTES,
    FIELD_ESP_NOW_SUPPORT,
    FIELD_WIFI_SUPPORT,
    FIELD_BLUETOOTH_CLASSIC_SUPPORT,
    FIELD_BLUETOOTH_BLE_SUPPORT,
    FIELD_COUNT
} kct_mcu_profile_field;

typedef struct
{
    char device_id[TEXT_CAPACITY];
    char device_name[TEXT_CAPACITY];
    char manufacturer[TEXT_CAPACITY];
    char device_model[TEXT_CAPACITY];
    char revision[TEXT_CAPACITY];
    char chip[TEXT_CAPACITY];
    char module[TEXT_CAPACITY];
    char profile[TEXT_CAPACITY];
    char sd_card_spi_host[TEXT_CAPACITY];
    char esp_now_support[TEXT_CAPACITY];
    char wifi_support[TEXT_CAPACITY];
    char bluetooth_classic_support[TEXT_CAPACITY];
    char bluetooth_ble_support[TEXT_CAPACITY];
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

_Static_assert(FIELD_COUNT < 64, "YAML field mask must fit uint64_t");

/// @brief Convert one validated wireless entry to its generated C name.
static const char *kct_mcu_profile_generator_wireless_support_enum(const char *value)
{
    if(strcmp(value, "supported") == 0)
    {
        return "KCT_MCU_DEVELOPMENT_DEVICES_WIRELESS_SUPPORTED";
    }

    if(strcmp(value, "not_supported") == 0)
    {
        return "KCT_MCU_DEVELOPMENT_DEVICES_WIRELESS_NOT_SUPPORTED";
    }

    return "KCT_MCU_DEVELOPMENT_DEVICES_WIRELESS_AUTO";
}

/// @brief Parse one field using the shared typed schema.
static bool kct_mcu_profile_generator_assign_field(void *context, const char *section, const char *key,
    const char *value)
{
    typedef kct_mcu_profile_configuration profile_type;
    static const kct_device_configuration_yaml_field kct_mcu_profile_field_descriptors[] =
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
        {"device", "profile", FIELD_PROFILE, KCT_YAML_STRING, offsetof(profile_type, profile), sizeof(((profile_type
            *)0)->profile), 0L, 0L},
        {"wireless", "esp_now", FIELD_ESP_NOW_SUPPORT, KCT_YAML_STRING, offsetof(profile_type, esp_now_support),
            sizeof(((profile_type *)0)->esp_now_support), 0L, 0L},
        {"wireless", "wifi", FIELD_WIFI_SUPPORT, KCT_YAML_STRING, offsetof(profile_type, wifi_support),
            sizeof(((profile_type *)0)->wifi_support), 0L, 0L},
        {"wireless", "bluetooth_classic", FIELD_BLUETOOTH_CLASSIC_SUPPORT, KCT_YAML_STRING, offsetof(profile_type,
            bluetooth_classic_support), sizeof(((profile_type *)0)->bluetooth_classic_support), 0L, 0L},
        {"wireless", "bluetooth_ble", FIELD_BLUETOOTH_BLE_SUPPORT, KCT_YAML_STRING, offsetof(profile_type,
            bluetooth_ble_support), sizeof(((profile_type *)0)->bluetooth_ble_support), 0L, 0L},
        {"requirements", "minimum_flash_bytes", FIELD_MINIMUM_FLASH_BYTES, KCT_YAML_INTEGER, offsetof(profile_type,
            minimum_flash_bytes), 1u, 0L, 1073741824L},
        {"requirements", "minimum_accessible_psram_bytes", FIELD_MINIMUM_ACCESSIBLE_PSRAM_BYTES, KCT_YAML_INTEGER,
            offsetof(profile_type, minimum_accessible_psram_bytes), 1u, 0L, 1073741824L},
        {"pins", "i2c_sda", FIELD_I2C_SDA, KCT_YAML_INTEGER, offsetof(profile_type, i2c_sda), 1u, -1L, 63L},
        {"pins", "i2c_scl", FIELD_I2C_SCL, KCT_YAML_INTEGER, offsetof(profile_type, i2c_scl), 1u, -1L, 63L},
        {"pins", "spi_cs", FIELD_SPI_CS, KCT_YAML_INTEGER, offsetof(profile_type, spi_cs), 1u, -1L, 63L},
        {"pins", "spi_sck", FIELD_SPI_SCK, KCT_YAML_INTEGER, offsetof(profile_type, spi_sck), 1u, -1L, 63L},
        {"pins", "spi_mosi", FIELD_SPI_MOSI, KCT_YAML_INTEGER, offsetof(profile_type, spi_mosi), 1u, -1L, 63L},
        {"pins", "spi_miso", FIELD_SPI_MISO, KCT_YAML_INTEGER, offsetof(profile_type, spi_miso), 1u, -1L, 63L},
        {"pins", "uart_tx", FIELD_UART_TX, KCT_YAML_INTEGER, offsetof(profile_type, uart_tx), 1u, -1L, 63L},
        {"pins", "uart_rx", FIELD_UART_RX, KCT_YAML_INTEGER, offsetof(profile_type, uart_rx), 1u, -1L, 63L},
        {"pins", "onboard_led", FIELD_ONBOARD_LED, KCT_YAML_INTEGER, offsetof(profile_type, onboard_led), 1u, -1L, 63L},
        {"fixed_gpio", "rgb_led_data", FIELD_RGB_LED_DATA, KCT_YAML_INTEGER, offsetof(profile_type, fixed_gpio[0]), 1u,
            -1L, 63L},
        {"fixed_gpio", "current_sense_output", FIELD_CURRENT_SENSE_OUTPUT, KCT_YAML_INTEGER, offsetof(profile_type,
            fixed_gpio[1]), 1u, -1L, 63L},
        {"storage", "sd_card_spi_host", FIELD_SD_CARD_SPI_HOST, KCT_YAML_STRING, offsetof(profile_type,
            sd_card_spi_host), sizeof(((profile_type *)0)->sd_card_spi_host), 0L, 0L},
        {"fixed_gpio", "sd_card_chip_select", FIELD_SD_CARD_CHIP_SELECT, KCT_YAML_INTEGER, offsetof(profile_type,
            fixed_gpio[2]), 1u, -1L, 63L},
        {"fixed_gpio", "sd_card_command", FIELD_SD_CARD_COMMAND, KCT_YAML_INTEGER, offsetof(profile_type,
            fixed_gpio[3]), 1u, -1L, 63L},
        {"fixed_gpio", "sd_card_clock", FIELD_SD_CARD_CLOCK, KCT_YAML_INTEGER, offsetof(profile_type, fixed_gpio[4]),
            1u, -1L, 63L},
        {"fixed_gpio", "sd_card_data_zero", FIELD_SD_CARD_DATA_ZERO, KCT_YAML_INTEGER, offsetof(profile_type,
            fixed_gpio[5]), 1u, -1L, 63L},
        {"fixed_gpio", "usb_data_plus", FIELD_USB_DATA_PLUS, KCT_YAML_INTEGER, offsetof(profile_type, fixed_gpio[6]),
            1u, -1L, 63L},
        {"fixed_gpio", "usb_data_minus", FIELD_USB_DATA_MINUS, KCT_YAML_INTEGER, offsetof(profile_type, fixed_gpio[7]),
            1u, -1L, 63L},
        {"pins", "digital", FIELD_DIGITAL, KCT_YAML_INTEGER_LIST, offsetof(profile_type, digital), sizeof(((profile_type
            *)0)->digital) / sizeof(int), -1L, 63L},
        {"pins", "analog", FIELD_ANALOG, KCT_YAML_INTEGER_LIST, offsetof(profile_type, analog), sizeof(((profile_type
            *)0)->analog) / sizeof(int), -1L, 63L},
    };

    kct_mcu_profile_configuration *configuration = context;
    return kct_device_configuration_yaml_assign_field(configuration, &configuration->seen_fields,
        kct_mcu_profile_field_descriptors,
        sizeof(kct_mcu_profile_field_descriptors) / sizeof(kct_mcu_profile_field_descriptors[0]), section, key, value,
        false);
}

/// @brief Validate a complete MCU development device YAML profile.
/// @details Require every documented field, a recognised profile name and a supported chip declaration; named boards
/// must request ESP32-S3.
/// @param path Selected YAML file.
/// @param configuration Receives parsed board values.
/// @return true for a complete profile matching the schema.
static bool kct_mcu_profile_generator_parse_configuration(const char *path,
    kct_mcu_profile_configuration *configuration)
{
    kct_device_configuration_yaml_reader reader;
    if(!kct_device_configuration_yaml_open(&reader, path, TEXT_CAPACITY))
    {
        return false;
    }

    memset(configuration, 0, sizeof(*configuration));
    // Every field in the MCU schema is mandatory, even if its pin is -1.
    const uint64_t required_fields = (UINT64_C(1) << FIELD_COUNT) - UINT64_C(1);
    bool success =
        kct_device_configuration_yaml_read_fields(&reader, configuration, kct_mcu_profile_generator_assign_field);
    if(success && configuration->seen_fields != required_fields)
    {
        fprintf(stderr, "YAML configuration is incomplete (seen 0x%" PRIx64 ", required 0x%" PRIx64 ")\n",
            configuration->seen_fields, required_fields);
        success = false;
    }

    if(success && strcmp(configuration->esp_now_support, "auto") != 0 &&
        strcmp(configuration->esp_now_support, "supported") != 0 &&
        strcmp(configuration->esp_now_support, "not_supported") != 0)
    {
        fprintf(stderr,
            "wireless.esp_now must be auto, supported "
            "or not_supported\n");
        success = false;
    }

    // All three radio types have the same simple capability vocabulary.
    const char *names[] = {"wifi", "bluetooth_classic", "bluetooth_ble"};
    const char *values[] =
    {
        configuration->wifi_support,
        configuration->bluetooth_classic_support, configuration->bluetooth_ble_support
    };
    for(size_t index = 0u; success && index < 3u; ++index)
    {
        if(strcmp(values[index], "auto") != 0 && strcmp(values[index], "supported") != 0 &&
            strcmp(values[index], "not_supported") != 0)
        {
            fprintf(stderr,
                "wireless.%s must be auto, supported "
                "or not_supported\n",
                names[index]);
            success = false;
        }
    }

    // Some ESP32-S3 chips have BLE but cannot run Bluetooth Classic.
    if(success && strcmp(configuration->chip, "ESP32-S3") == 0 &&
        strcmp(configuration->bluetooth_classic_support, "supported") == 0)
    {
        fprintf(stderr, "ESP32-S3 does not support Bluetooth Classic\n");
        success = false;
    }

    // An SPI host must be declared, never inferred from peripheral counts. A board without an SD card must explicitly
    // use none.
    const bool host_none = strcmp(configuration->sd_card_spi_host, "none") == 0;
    const bool host_spi2 = strcmp(configuration->sd_card_spi_host, "spi2") == 0;
    const bool host_spi3 = strcmp(configuration->sd_card_spi_host, "spi3") == 0;
    if(success && !host_none && !host_spi2 && !host_spi3)
    {
        fprintf(stderr,
            "storage.sd_card_spi_host must be "
            "none, spi2 or spi3\n");
        success = false;
    }

    // Refuse incomplete or contradictory board storage descriptions.
    // Indices 2..5 are CS, MOSI, SCK and MISO in the fixed GPIO list.
    bool any_sd_gpio = false;
    bool all_sd_gpio = true;
    for(size_t index = 2u; index <= 5u; index++)
    {
        any_sd_gpio = any_sd_gpio || configuration->fixed_gpio[index] >= 0;
        all_sd_gpio = all_sd_gpio && configuration->fixed_gpio[index] >= 0;
    }

    if(success && (any_sd_gpio != all_sd_gpio || (host_none && any_sd_gpio) || (!host_none && !all_sd_gpio)))
    {
        fprintf(stderr,
            "SD-card SPI host and four GPIOs must "
            "be configured together\n");
        success = false;
    }

    if(success && strcmp(configuration->device_id, "") == 0)
    {
        fprintf(stderr, "device.id must not be empty\n");
        success = false;
    }

    if(success && strcmp(configuration->profile, "generic") != 0 &&
        strcmp(configuration->profile, "espduino_s3") != 0 &&
        strcmp(configuration->profile, "keyestudio_esp32_s3_pro") != 0 &&
        strcmp(configuration->profile, "guition_jc4827w543c") != 0 &&
        strcmp(configuration->profile, "waveshare_esp32_s3_touch_lcd_4b") != 0)
    {
        fprintf(stderr, "Unsupported device.profile '%s'\n", configuration->profile);
        success = false;
    }

    if(success && strcmp(configuration->chip, "any") != 0 && strcmp(configuration->chip, "ESP32-S3") != 0)
    {
        fprintf(stderr, "Unsupported device.chip '%s' (supported: any, ESP32-S3)\n", configuration->chip);
        success = false;
    }

    if(success && strcmp(configuration->profile, "generic") != 0 && strcmp(configuration->chip, "ESP32-S3") != 0)
    {
        fprintf(stderr, "Named profiles must use device.chip: ESP32-S3\n");
        success = false;
    }

    return success;
}

/// @brief Write a C array initializer for GPIO values.
/// @details Render every pin as gpio_num_t, including -1 entries which represent unavailable or undocumented
/// assignments.
/// @param output Generated C output.
/// @param values Array of GPIO numbers.
/// @param count Number of entries to emit.
/// @return true if the entire array is written.
static bool kct_mcu_profile_generator_emit_integer_array(FILE *output, const int *values, size_t count)
{
    if(fputc('{', output) == EOF)
    {
        return false;
    }

    for(size_t index = 0u; index < count; index++)
    {
        const char *separator = index == 0u ? " " : ", ";

        if(index != 0u && index % 6u == 0u)
        {
            separator = ",\n            ";
        }

        if(fprintf(output, "%s%d", separator, values[index]) < 0)
        {
            return false;
        }
    }

    return fputs(" }", output) >= 0;
}

/// @brief Generate the MCU board configuration C object.
/// @details Convert the YAML board identifier to a public enum, emit immutable metadata and pin arrays, and delete
/// partial output after write errors.
/// @param output_path Generated C source filename.
/// @param configuration Validated board values.
/// @return true if the file was successfully generated.
static bool kct_mcu_profile_generator_generate_source(const char *output_path,
    const kct_mcu_profile_configuration *configuration)
{
    FILE *output = fopen(output_path, "w");
    if(output == NULL)
    {
        fprintf(stderr, "Could not create generated C source '%s'\n", output_path);
        return false;
    }

    // Convert the validated YAML profile id into its stable public C enum.
    const char *profile_enum = "KCT_MCU_DEVELOPMENT_DEVICES_MODEL_GENERIC";
    if(strcmp(configuration->profile, "espduino_s3") == 0)
    {
        profile_enum = "KCT_MCU_DEVELOPMENT_DEVICES_MODEL_ESPDUINO_S3";
    }
    else if(strcmp(configuration->profile, "keyestudio_esp32_s3_pro") == 0)
    {
        profile_enum = "KCT_MCU_DEVELOPMENT_DEVICES_MODEL_KEYESTUDIO_ESP32_S3_PRO";
    }
    else if(strcmp(configuration->profile, "guition_jc4827w543c") == 0)
    {
        profile_enum = "KCT_MCU_DEVELOPMENT_DEVICES_MODEL_GUITION_JC4827W543C";
    }
    else if(strcmp(configuration->profile, "waveshare_esp32_s3_touch_lcd_4b") == 0)
    {
        profile_enum = "KCT_MCU_DEVELOPMENT_DEVICES_MODEL_WAVESHARE_ESP32_S3_TOUCH_LCD_4B";
    }

    const char *esp_now_enum = "KCT_MCU_DEVELOPMENT_DEVICES_ESP_NOW_AUTO";
    if(strcmp(configuration->esp_now_support, "supported") == 0)
    {
        esp_now_enum = "KCT_MCU_DEVELOPMENT_DEVICES_ESP_NOW_SUPPORTED";
    }
    else if(strcmp(configuration->esp_now_support, "not_supported") == 0)
    {
        esp_now_enum = "KCT_MCU_DEVELOPMENT_DEVICES_ESP_NOW_NOT_SUPPORTED";
    }

    const char *sd_spi_enum = "KCT_MCU_DEVELOPMENT_DEVICES_SD_CARD_SPI_HOST_NONE";
    if(strcmp(configuration->sd_card_spi_host, "spi2") == 0)
    {
        sd_spi_enum = "KCT_MCU_DEVELOPMENT_DEVICES_SD_CARD_SPI_HOST_SPI2";
    }
    else if(strcmp(configuration->sd_card_spi_host, "spi3") == 0)
    {
        sd_spi_enum = "KCT_MCU_DEVELOPMENT_DEVICES_SD_CARD_SPI_HOST_SPI3";
    }

    bool success = true;
    // Stop writing if an output operation fails. A partial C file is removed below so it cannot be mistaken for a
    // completed build product.
    success = success &&
        fprintf(output,
            "// Generated from a device YAML file. Do not edit this "
            "file directly.\n"
            "#include \"kct_device_configuration_mcu_development_devices.h\"\n\n"
            "const %s *\n%s(void)\n{\n    static const %s profile =\n    {\n",
            "kct_device_configuration_mcu_development_devices_build_configuration",
            "kct_device_configuration_get_mcu_development_devices_build_profile",
            "kct_device_configuration_mcu_development_devices_build_configuration") >= 0;
    success = success && fprintf(output, "    .device_id = ") >= 0 &&
        kct_device_configuration_yaml_emit_c_string(output, configuration->device_id);
    success = success && fprintf(output, ",\n    .device_name = ") >= 0 &&
        kct_device_configuration_yaml_emit_c_string(output, configuration->device_name);
    success = success && fprintf(output, ",\n    .manufacturer = ") >= 0 &&
        kct_device_configuration_yaml_emit_c_string(output, configuration->manufacturer);
    success = success && fprintf(output, ",\n    .device_model = ") >= 0 &&
        kct_device_configuration_yaml_emit_c_string(output, configuration->device_model);
    success = success && fprintf(output, ",\n    .hardware_revision = ") >= 0 &&
        kct_device_configuration_yaml_emit_c_string(output, configuration->revision);
    success = success && fprintf(output, ",\n    .microcontroller_chip = ") >= 0 &&
        kct_device_configuration_yaml_emit_c_string(output, configuration->chip);
    success = success && fprintf(output, ",\n    .microcontroller_module = ") >= 0 &&
        kct_device_configuration_yaml_emit_c_string(output, configuration->module);
    success = success &&
        fprintf(output,
            ",\n    .minimum_flash_bytes = %du,\n    "
            ".minimum_accessible_psram_bytes = %du",
            configuration->minimum_flash_bytes, configuration->minimum_accessible_psram_bytes) >= 0;
    success = success &&
        fprintf(output,
            ",\n    .esp_now_support = %s,\n"
            "    .wifi_support = %s,\n"
            "    .bluetooth_classic_support = %s,\n"
            "    .bluetooth_ble_support = %s,\n"
            "    .sd_card_spi_host = %s,\n"
            "    .board_model = %s,\n    .pin_mapping = {\n"
            "        .digital_gpio_numbers = ",
            esp_now_enum, kct_mcu_profile_generator_wireless_support_enum(configuration->wifi_support),
            kct_mcu_profile_generator_wireless_support_enum(configuration->bluetooth_classic_support),
            kct_mcu_profile_generator_wireless_support_enum(configuration->bluetooth_ble_support), sd_spi_enum,
            profile_enum) >= 0;
    success = success && kct_mcu_profile_generator_emit_integer_array(output, configuration->digital, 14u);
    success = success && fprintf(output, ",\n        .analog_gpio_numbers = ") >= 0;
    success = success && kct_mcu_profile_generator_emit_integer_array(output, configuration->analog, 6u);
    success = success &&
        fprintf(output,
            ",\n        .i2c_data_gpio_number = %d,\n"
            "        .i2c_clock_gpio_number = %d,\n"
            "        .spi_chip_select_gpio_number = %d,\n"
            "        .spi_clock_gpio_number = %d,\n"
            "        .spi_controller_out_gpio_number = %d,\n"
            "        .spi_controller_in_gpio_number = %d,\n"
            "        .uart_transmit_gpio_number = %d,\n"
            "        .uart_receive_gpio_number = %d,\n"
            "        .onboard_led_gpio_number = %d\n"
            "    },\n    .fixed_gpio_numbers = ",
            configuration->i2c_sda, configuration->i2c_scl, configuration->spi_cs, configuration->spi_sck,
            configuration->spi_mosi, configuration->spi_miso, configuration->uart_tx, configuration->uart_rx,
            configuration->onboard_led) >= 0;
    success = success && kct_mcu_profile_generator_emit_integer_array(output, configuration->fixed_gpio, 8u);
    success = success && fprintf(output, "\n    };\n    return &profile;\n}\n") >= 0;

    return kct_device_configuration_yaml_finish_output(output, output_path, success);
}

/// @brief Run the MCU development device profile generator.
/// @details Require an input and output filename, verify device.id matches device.profile and reject any failed parsing
/// or emission.
/// @param argument_count Command-line argument count.
/// @param arguments Program name and input/output paths.
/// @return EXIT_SUCCESS or EXIT_FAILURE according to generation outcome.
int main(int argument_count, char **arguments)
{
    if(argument_count != 3)
    {
        fprintf(stderr, "Usage: %s <device.yaml> <generated_config.c>\n", arguments[0]);
        return EXIT_FAILURE;
    }

    kct_mcu_profile_configuration configuration = {0};
    if(!kct_mcu_profile_generator_parse_configuration(arguments[1], &configuration))
    {
        return EXIT_FAILURE;
    }

    // The MCU-board schema uses the same identifier for device.id and device.profile.
    if(strcmp(configuration.device_id, configuration.profile) != 0)
    {
        fprintf(stderr, "YAML device.id must match device.profile\n");

        return EXIT_FAILURE;
    }

    if(!kct_mcu_profile_generator_generate_source(arguments[2], &configuration))
    {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

// End of file.
