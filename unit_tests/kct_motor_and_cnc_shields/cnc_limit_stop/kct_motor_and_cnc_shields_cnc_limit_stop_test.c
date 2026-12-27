///
/// @file kct_motor_and_cnc_shields_cnc_limit_stop_test.c
///
/// @brief Verify CNC arming, limit stops and fault recovery.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "esp_rom_sys.h"

#include "kct_unit_test_check.h"
#include "kct_cnc_motion.h"

// This test links only the software motion controller.
esp_err_t kct_cnc_motion_hardware_release(kct_cnc_motion *motion)
{
    (void)motion;
    return ESP_ERR_INVALID_STATE;
}

typedef struct
{
    bool motors_enabled;
    bool maximum_limit_active;
    unsigned pulse_count;
    unsigned delay_count;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture;
    return &fixture;
}

/// @brief Test double for kct_cnc_shield_set_motors_enabled().
esp_err_t kct_cnc_shield_set_motors_enabled(kct_cnc_shield *shield, bool enable)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(shield != NULL, __FILE__, __LINE__);
    mock->motors_enabled = enable;
    return ESP_OK;
}

/// @brief Test double for kct_cnc_shield_set_axis_direction().
esp_err_t kct_cnc_shield_set_axis_direction(kct_cnc_shield *shield, kct_cnc_axis axis, bool positive)
{
    kct_unit_test_check(shield != NULL, __FILE__, __LINE__);
    kct_unit_test_check(KCT_CNC_AXIS_X == axis, __FILE__, __LINE__);
    kct_unit_test_check(positive, __FILE__, __LINE__);
    return ESP_OK;
}

/// @brief Test double for kct_cnc_shield_read_minimum_limit().
esp_err_t kct_cnc_shield_read_minimum_limit(kct_cnc_shield *shield, kct_cnc_axis axis, bool *active)
{
    kct_unit_test_check(shield != NULL, __FILE__, __LINE__);
    kct_unit_test_check(KCT_CNC_AXIS_X == axis, __FILE__, __LINE__);
    *active = false;
    return ESP_OK;
}

/// @brief Test double for kct_cnc_shield_read_maximum_limit().
esp_err_t kct_cnc_shield_read_maximum_limit(kct_cnc_shield *shield, kct_cnc_axis axis, bool *active)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(shield != NULL, __FILE__, __LINE__);
    kct_unit_test_check(KCT_CNC_AXIS_X == axis, __FILE__, __LINE__);
    *active = mock->maximum_limit_active;
    return ESP_OK;
}

/// @brief Test double for kct_cnc_shield_pulse_axis().
esp_err_t kct_cnc_shield_pulse_axis(kct_cnc_shield *shield, kct_cnc_axis axis)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(shield != NULL, __FILE__, __LINE__);
    kct_unit_test_check(KCT_CNC_AXIS_X == axis, __FILE__, __LINE__);
    kct_unit_test_check(mock->motors_enabled, __FILE__, __LINE__);
    ++mock->pulse_count;
    return ESP_OK;
}

/// @brief Test double for esp_rom_delay_us().
void esp_rom_delay_us(uint32_t microseconds)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(10u == microseconds, __FILE__, __LINE__);
    ++mock->delay_count;
}

static esp_err_t paced_delay(void *context, uint32_t interval)
{
    kct_unit_test_check(interval == 10u, __FILE__, __LINE__);
    unsigned *calls = context;
    (*calls)++;
    return ESP_ERR_TIMEOUT;
}

static esp_err_t limit_during_wait(void *context, uint32_t interval)
{
    kct_test_fixture *mock = kct_get_fixture();
    (void)context;
    kct_unit_test_check(interval == 10u, __FILE__, __LINE__);
    mock->maximum_limit_active = true;
    return ESP_OK;
}

/// @brief Verify CNC arming, limit stops and fault recovery.
static void test_cnc_limit_stop(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_cnc_shield shield =
    {
        .initialized = true
    };
    shield.configuration.x_axis.axis_enabled = true;
    shield.configuration.x_axis.minimum_limit_gpio_number = 1;
    shield.configuration.x_axis.maximum_limit_gpio_number = 2;
    kct_cnc_motion motion = {0};

    // Initialise with motors disabled; arming requires a direction.
    kct_unit_test_check(ESP_OK == kct_cnc_motion_initialize(&motion, &shield), __FILE__, __LINE__);
    kct_unit_test_check(!mock->motors_enabled, __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_STATE == kct_cnc_motion_arm(&motion), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_cnc_motion_set_direction(&motion, KCT_CNC_AXIS_X, true), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_cnc_motion_arm(&motion), __FILE__, __LINE__);
    kct_unit_test_check(mock->motors_enabled, __FILE__, __LINE__);

    // Verify the step count and delays between pulses.
    kct_unit_test_check(ESP_OK == kct_cnc_motion_run_steps(&motion, KCT_CNC_AXIS_X, 3, 10), __FILE__, __LINE__);
    kct_unit_test_check(3u == mock->pulse_count, __FILE__, __LINE__);
    kct_unit_test_check(2u == mock->delay_count, __FILE__, __LINE__);

    // Assert the maximum limit; the next pulse must latch a fault and disable the motors.
    mock->maximum_limit_active = true;
    kct_unit_test_check(ESP_ERR_INVALID_STATE == kct_cnc_motion_pulse(&motion, KCT_CNC_AXIS_X), __FILE__, __LINE__);
    kct_unit_test_check(kct_cnc_motion_fault_is_latched(&motion), __FILE__, __LINE__);
    kct_unit_test_check(!mock->motors_enabled, __FILE__, __LINE__);
    kct_unit_test_check(3u == mock->pulse_count, __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_STATE == kct_cnc_motion_clear_fault(&motion), __FILE__, __LINE__);

    // Allow fault clearance only after the limit is released.
    mock->maximum_limit_active = false;
    kct_unit_test_check(ESP_OK == kct_cnc_motion_clear_fault(&motion), __FILE__, __LINE__);
    kct_unit_test_check(!kct_cnc_motion_fault_is_latched(&motion), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_cnc_motion_set_direction(&motion, KCT_CNC_AXIS_X, true), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_cnc_motion_arm(&motion), __FILE__, __LINE__);
    unsigned calls = 0u;
    kct_unit_test_check(ESP_ERR_TIMEOUT ==
            kct_cnc_motion_run_steps_paced(&motion, KCT_CNC_AXIS_X, 3, 10, paced_delay, &calls),
        __FILE__, __LINE__);
    kct_unit_test_check(
        calls == 1u && mock->pulse_count == 4u && !mock->motors_enabled && kct_cnc_motion_fault_is_latched(&motion),
        __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_cnc_motion_clear_fault(&motion), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_cnc_motion_set_direction(&motion, KCT_CNC_AXIS_X, true), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_cnc_motion_arm(&motion), __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_STATE ==
            kct_cnc_motion_run_line_xy_paced(&motion, 3, 0, 10, 10, 0, limit_during_wait, NULL),
        __FILE__, __LINE__);
    kct_unit_test_check(mock->pulse_count == 5u && !mock->motors_enabled && kct_cnc_motion_fault_is_latched(&motion),
        __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_cnc_limit_stop();
    return 0;
}

// End of file.
