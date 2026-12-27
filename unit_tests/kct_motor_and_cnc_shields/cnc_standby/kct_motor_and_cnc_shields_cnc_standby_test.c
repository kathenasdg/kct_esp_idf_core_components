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

static unsigned level_calls;
static unsigned output_calls;
static unsigned reset_calls;
static unsigned axis_output_calls;
static unsigned axis_level_calls;
static unsigned expected_idle_level = 1u;
static unsigned enable_level;
static bool fail_level;
static bool fail_direction;

esp_err_t gpio_set_level(gpio_num_t pin, unsigned level)
{
    if(pin == 21)
    {
        ++level_calls;
        if(fail_level)
        {
            return ESP_FAIL;
        }
        enable_level = level;
    }
    else
    {
        ++axis_level_calls;
    }
    return ESP_OK;
}

esp_err_t gpio_set_direction(gpio_num_t pin, int mode)
{
    kct_unit_test_check(mode == GPIO_MODE_OUTPUT, __FILE__, __LINE__);
    if(pin == 21)
    {
        kct_unit_test_check(level_calls > 0u, __FILE__, __LINE__);
        kct_unit_test_check(enable_level == expected_idle_level, __FILE__, __LINE__);
        ++output_calls;
        if(fail_direction)
        {
            return ESP_FAIL;
        }
    }
    else
    {
        ++axis_output_calls;
    }
    return ESP_OK;
}

esp_err_t gpio_reset_pin(gpio_num_t pin)
{
    kct_unit_test_check(pin != 21, __FILE__, __LINE__);
    ++reset_calls;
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
    kct_cnc_shield_configuration configuration = {0};
    kct_cnc_shield shield = {0};
    kct_unit_test_check(kct_cnc_shield_get_default_configuration(KCT_CNC_SHIELD_CNC_V3, KCT_MOTOR_DRIVER_DRV8825,
        &configuration) == ESP_OK,
        __FILE__, __LINE__);
    configuration.shared_enable_gpio_number = 21;
    kct_unit_test_check(kct_cnc_shield_initialize(&shield, &configuration) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(shield.initialized && level_calls == 1u && output_calls == 1u && enable_level == 1u &&
            axis_output_calls == 0u && axis_level_calls == 0u,
        __FILE__, __LINE__);
    kct_unit_test_check(kct_cnc_shield_set_motors_enabled(&shield, true) == ESP_ERR_INVALID_STATE && level_calls == 1u,
        __FILE__, __LINE__);
    kct_unit_test_check(kct_cnc_shield_pulse_axis(&shield, KCT_CNC_AXIS_X) == ESP_ERR_INVALID_STATE, __FILE__,
        __LINE__);
    kct_unit_test_check(kct_cnc_shield_set_motors_enabled(&shield, false) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_cnc_shield_deinitialize(&shield) == ESP_OK && !shield.initialized &&
            !shield.configuration_captured && reset_calls == 0u && enable_level == 1u,
        __FILE__, __LINE__);

    // A failed latch write must not configure the enable output.
    fail_level = true;
    output_calls = 0u;
    kct_unit_test_check(kct_cnc_shield_initialize(&shield, &configuration) == ESP_FAIL && !shield.initialized &&
            output_calls == 0u,
        __FILE__, __LINE__);
    fail_level = false;
    kct_unit_test_check(kct_cnc_shield_deinitialize(&shield) == ESP_OK, __FILE__, __LINE__);

    fail_direction = true;
    kct_unit_test_check(kct_cnc_shield_initialize(&shield, &configuration) == ESP_FAIL && !shield.initialized &&
            enable_level == 1u,
        __FILE__, __LINE__);
    fail_direction = false;

    // Active-high board variants also preload their own inactive level.
    configuration.enable_active_high = true;
    expected_idle_level = 0u;
    kct_unit_test_check(kct_cnc_shield_initialize(&shield, &configuration) == ESP_OK && enable_level == 0u, __FILE__,
        __LINE__);
    kct_unit_test_check(kct_cnc_shield_set_motors_enabled(&shield, true) == ESP_ERR_INVALID_STATE && enable_level == 0u,
        __FILE__, __LINE__);
    kct_unit_test_check(kct_cnc_shield_deinitialize(&shield) == ESP_OK && enable_level == 0u, __FILE__, __LINE__);
    configuration.enable_active_high = false;
    expected_idle_level = 1u;

    // Existing axis-enabled operation retains its enable/disable semantics.
    configuration.x_axis.axis_enabled = true;
    configuration.x_axis.step_gpio_number = 18;
    configuration.x_axis.direction_gpio_number = 14;
    kct_unit_test_check(kct_cnc_shield_initialize(&shield, &configuration) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_cnc_shield_set_motors_enabled(&shield, true) == ESP_OK && enable_level == 0u, __FILE__,
        __LINE__);
    kct_unit_test_check(kct_cnc_shield_deinitialize(&shield) == ESP_OK && enable_level == 1u && reset_calls == 2u &&
            axis_output_calls == 2u && axis_level_calls == 2u,
        __FILE__, __LINE__);

    return EXIT_SUCCESS;
}

// End of file.
