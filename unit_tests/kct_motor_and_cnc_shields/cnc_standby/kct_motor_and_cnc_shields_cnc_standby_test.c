///
/// @file kct_motor_and_cnc_shields_cnc_standby_test.c
///
/// @brief Verify disabled-only CNC shield commissioning and ENABLE startup ordering.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_cnc_shield.h"
#include "kct_unit_test_check.h"

typedef struct
{
    unsigned level_calls;
    unsigned output_calls;
    unsigned reset_calls;
    unsigned axis_output_calls;
    unsigned axis_level_calls;
    unsigned expected_idle_level;
    unsigned enable_level;
    bool fail_level;
    bool fail_direction;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture = {.expected_idle_level = 1u};
    return &fixture;
}

esp_err_t gpio_set_level(gpio_num_t pin, unsigned level)
{
    kct_test_fixture *mock = kct_get_fixture();
    if(pin == 21)
    {
        ++mock->level_calls;
        if(mock->fail_level)
        {
            return ESP_FAIL;
        }
        mock->enable_level = level;
    }
    else
    {
        ++mock->axis_level_calls;
    }
    return ESP_OK;
}

esp_err_t gpio_set_direction(gpio_num_t pin, int mode)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(mode == GPIO_MODE_OUTPUT, __FILE__, __LINE__);
    if(pin == 21)
    {
        kct_unit_test_check(mock->level_calls > 0u, __FILE__, __LINE__);
        kct_unit_test_check(mock->enable_level == mock->expected_idle_level, __FILE__, __LINE__);
        ++mock->output_calls;
        if(mock->fail_direction)
        {
            return ESP_FAIL;
        }
    }
    else
    {
        ++mock->axis_output_calls;
    }
    return ESP_OK;
}

esp_err_t gpio_reset_pin(gpio_num_t pin)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(pin != 21, __FILE__, __LINE__);
    ++mock->reset_calls;
    return ESP_OK;
}

esp_err_t gpio_set_pull_mode(gpio_num_t pin, int mode)
{
    (void)pin;
    (void)mode;
    return ESP_FAIL;
}

int gpio_get_level(gpio_num_t pin)
{
    (void)pin;
    return 0;
}

void esp_rom_delay_us(uint32_t microseconds)
{
    (void)microseconds;
}

int main(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_cnc_shield_configuration configuration = {0};
    kct_cnc_shield shield = {0};
    kct_unit_test_check(kct_cnc_shield_get_default_configuration(KCT_CNC_SHIELD_CNC_V3, KCT_MOTOR_DRIVER_DRV8825,
        &configuration) == ESP_OK,
        __FILE__, __LINE__);
    configuration.shared_enable_gpio_number = 21;
    kct_unit_test_check(kct_cnc_shield_initialize(&shield, &configuration) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(shield.initialized && mock->level_calls == 1u && mock->output_calls == 1u &&
            mock->enable_level == 1u && mock->axis_output_calls == 0u && mock->axis_level_calls == 0u,
        __FILE__, __LINE__);
    kct_unit_test_check(
        kct_cnc_shield_set_motors_enabled(&shield, true) == ESP_ERR_INVALID_STATE && mock->level_calls == 1u, __FILE__,
        __LINE__);
    kct_unit_test_check(kct_cnc_shield_pulse_axis(&shield, KCT_CNC_AXIS_X) == ESP_ERR_INVALID_STATE, __FILE__,
        __LINE__);
    kct_unit_test_check(kct_cnc_shield_set_motors_enabled(&shield, false) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_cnc_shield_deinitialize(&shield) == ESP_OK && !shield.initialized &&
            !shield.configuration_captured && mock->reset_calls == 0u && mock->enable_level == 1u,
        __FILE__, __LINE__);

    // A failed latch write must not configure the enable output.
    mock->fail_level = true;
    mock->output_calls = 0u;
    kct_unit_test_check(kct_cnc_shield_initialize(&shield, &configuration) == ESP_FAIL && !shield.initialized &&
            mock->output_calls == 0u,
        __FILE__, __LINE__);
    mock->fail_level = false;
    kct_unit_test_check(kct_cnc_shield_deinitialize(&shield) == ESP_OK, __FILE__, __LINE__);

    mock->fail_direction = true;
    kct_unit_test_check(kct_cnc_shield_initialize(&shield, &configuration) == ESP_FAIL && !shield.initialized &&
            mock->enable_level == 1u,
        __FILE__, __LINE__);
    mock->fail_direction = false;

    // Active-high board variants also preload their own inactive level.
    configuration.enable_active_high = true;
    mock->expected_idle_level = 0u;
    kct_unit_test_check(
        kct_cnc_shield_initialize(&shield, &configuration) == ESP_OK && mock->enable_level == 0u, __FILE__, __LINE__);
    kct_unit_test_check(
        kct_cnc_shield_set_motors_enabled(&shield, true) == ESP_ERR_INVALID_STATE && mock->enable_level == 0u, __FILE__,
        __LINE__);
    kct_unit_test_check(kct_cnc_shield_deinitialize(&shield) == ESP_OK && mock->enable_level == 0u, __FILE__, __LINE__);
    configuration.enable_active_high = false;
    mock->expected_idle_level = 1u;

    // Existing axis-enabled operation retains its enable/disable semantics.
    configuration.x_axis.axis_enabled = true;
    configuration.x_axis.step_gpio_number = 18;
    configuration.x_axis.direction_gpio_number = 14;
    kct_unit_test_check(kct_cnc_shield_initialize(&shield, &configuration) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(
        kct_cnc_shield_set_motors_enabled(&shield, true) == ESP_OK && mock->enable_level == 0u, __FILE__, __LINE__);
    kct_unit_test_check(kct_cnc_shield_deinitialize(&shield) == ESP_OK && mock->enable_level == 1u &&
            mock->reset_calls == 2u && mock->axis_output_calls == 2u && mock->axis_level_calls == 2u,
        __FILE__, __LINE__);

    return EXIT_SUCCESS;
}

// End of file.
