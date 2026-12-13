///
/// @file kct_display_with_mcu_devices_st7796s_commands_test.c
///
/// @brief Verify ST7796S command ordering, delays, rotation and failure short-circuiting.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_display_with_mcu_devices_st7796s.h"
#include "kct_display_with_mcu_devices_chip.h"
#include "kct_display_with_mcu_devices_protocol.h"

typedef struct {
    uint8_t command;
    uint8_t data;
    size_t data_size;
    uint32_t delay_milliseconds;
} command_record;

static command_record commands[8];
static size_t command_count;
static size_t failure_command;
static unsigned int custom_table_count;

/// @brief Capture commands and copy the single-byte payload before the caller returns.
esp_err_t kct_display_with_mcu_devices_protocol_write_command(kct_display_with_mcu_devices *display,
    uint8_t command, const uint8_t *data_bytes, size_t data_size)
{
    kct_unit_test_check(display != NULL && command_count < 8u && data_size <= 1u,
        __FILE__, __LINE__);
    commands[command_count++] = (command_record){
        .command = command,
        .data = data_size == 0u ? 0u : data_bytes[0],
        .data_size = data_size
    };
    return command_count == failure_command ? ESP_ERR_TIMEOUT : ESP_OK;
}

void kct_display_with_mcu_devices_protocol_delay(uint32_t delay_milliseconds)
{
    kct_unit_test_check(command_count > 0u, __FILE__, __LINE__);
    commands[command_count - 1u].delay_milliseconds = delay_milliseconds;
}

esp_err_t kct_display_with_mcu_devices_chip_run_initialization_table(kct_display_with_mcu_devices *display)
{
    kct_unit_test_check(display != NULL, __FILE__, __LINE__);
    custom_table_count++;
    return ESP_FAIL;
}

/// @brief Verify every default command and abort at each possible failed command.
static void test_initialization_commands(void)
{
    kct_display_with_mcu_devices display = {0};
    display.configuration.rotation = KCT_DISPLAY_WITH_MCU_DEVICES_ROTATION_NINETY;
    display.configuration.bus = KCT_DISPLAY_WITH_MCU_DEVICES_BUS_HARDWARE_SPI;
    kct_unit_test_check(ESP_OK == kct_display_with_mcu_devices_st7796s_validate_configuration(
        &display.configuration), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_display_with_mcu_devices_st7796s_initialize(&display),
        __FILE__, __LINE__);
    const uint8_t expected_commands[] = {0x01u, 0x11u, 0x3au, 0x36u, 0x29u};
    const uint32_t expected_delays[] = {150u, 120u, 0u, 0u, 20u};
    kct_unit_test_check(command_count == 5u, __FILE__, __LINE__);
    for(size_t index = 0u; index < 5u; index++) {
        kct_unit_test_check(commands[index].command == expected_commands[index], __FILE__, __LINE__);
        kct_unit_test_check(commands[index].delay_milliseconds == expected_delays[index],
            __FILE__, __LINE__);
        kct_unit_test_check(commands[index].data_size == (index == 2u || index == 3u ? 1u : 0u),
            __FILE__, __LINE__);
    }
    kct_unit_test_check(commands[2].data == 0x55u && commands[3].data == 0x28u, __FILE__, __LINE__);
    for(failure_command = 1u; failure_command <= 5u; failure_command++) {
        command_count = 0u;
        kct_unit_test_check(ESP_ERR_TIMEOUT == kct_display_with_mcu_devices_st7796s_initialize(&display),
            __FILE__, __LINE__);
        kct_unit_test_check(command_count == failure_command, __FILE__, __LINE__);
        kct_unit_test_check(commands[command_count - 1u].delay_milliseconds == 0u, __FILE__, __LINE__);
    }
    command_count = 0u;
    display.configuration.initialization_command_count = 1u;
    kct_unit_test_check(ESP_FAIL == kct_display_with_mcu_devices_st7796s_initialize(&display),
        __FILE__, __LINE__);
    kct_unit_test_check(custom_table_count == 1u && command_count == 0u, __FILE__, __LINE__);
}

/// @brief Check the memory-access-control byte for all supported rotations.
static void test_rotation_commands(void)
{
    kct_display_with_mcu_devices display = {0};
    const kct_display_with_mcu_devices_rotation rotations[] = {
        KCT_DISPLAY_WITH_MCU_DEVICES_ROTATION_ZERO,
        KCT_DISPLAY_WITH_MCU_DEVICES_ROTATION_NINETY,
        KCT_DISPLAY_WITH_MCU_DEVICES_ROTATION_ONE_HUNDRED_EIGHTY,
        KCT_DISPLAY_WITH_MCU_DEVICES_ROTATION_TWO_HUNDRED_SEVENTY
    };
    const uint8_t expected[] = {0x48u, 0x28u, 0x88u, 0xe8u};
    failure_command = 0u;
    command_count = 0u;
    for(size_t index = 0u; index < 4u; index++) {
        kct_unit_test_check(ESP_OK == kct_display_with_mcu_devices_st7796s_set_rotation(&display,
            rotations[index]), __FILE__, __LINE__);
        kct_unit_test_check(commands[index].command == 0x36u && commands[index].data_size == 1u &&
            commands[index].data == expected[index], __FILE__, __LINE__);
    }
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_initialization_commands();
    test_rotation_commands();
    return 0;
}

// End of file.
