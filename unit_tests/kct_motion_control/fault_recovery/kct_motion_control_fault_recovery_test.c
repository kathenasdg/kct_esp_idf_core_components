///
/// @file kct_motion_control_fault_recovery_test.c
///
/// @brief Verify watchdog, feedback and actuator faults require recalibration.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_motion_control.h"

typedef struct
{
    bool drives_enabled;
    int32_t measured_position;
    esp_err_t write_result;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture = {.write_result = ESP_OK};
    return &fixture;
}

static esp_err_t write_joint(size_t index, int32_t position_millidegrees)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(index == 0u && mock->drives_enabled, __FILE__, __LINE__);
    if(mock->write_result == ESP_OK)
    {
        mock->measured_position = position_millidegrees;
    }
    return mock->write_result;
}

static esp_err_t read_joint(size_t index, int32_t *position_millidegrees)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(index == 0u && position_millidegrees != NULL, __FILE__, __LINE__);
    *position_millidegrees = mock->measured_position;
    return ESP_OK;
}

static esp_err_t enable_drives(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    mock->drives_enabled = true;
    return ESP_OK;
}

static esp_err_t disable_drives(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    mock->drives_enabled = false;
    return ESP_OK;
}

/// @brief Clear a latched fault and establish a fresh measured pose before arming.
static void recover_motion(kct_motion_control_system *control)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(KCT_MOTION_STATE_FAULT == kct_motion_control_system_get_state(control), __FILE__, __LINE__);
    kct_unit_test_check(
        !mock->drives_enabled && control->queue_count == 0u && !control->segment_active, __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_clear_fault(control), __FILE__, __LINE__);
    kct_unit_test_check(KCT_MOTION_STATE_NEEDS_POSITION == kct_motion_control_system_get_state(control), __FILE__,
        __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_STATE == kct_motion_control_system_arm(control), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_set_current_pose(control, &mock->measured_position, 1u),
        __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_arm(control), __FILE__, __LINE__);
}

/// @brief Exercise independent fault paths and confirm that queued motion is discarded.
static void test_motion_faults(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_motion_control_system control = {0};
    const kct_motion_joint_configuration joint =
    {
        .minimum_millidegrees = -90000,
        .maximum_millidegrees = 90000,
        .maximum_speed_millidegrees_per_second = 1000000,
        .maximum_acceleration_millidegrees_per_second_squared = 10000000,
        .permitted_tracking_error_millidegrees = 100
    };
    kct_unit_test_check(ESP_OK ==
            kct_motion_control_system_initialize(&control, &joint, 1u, write_joint, enable_drives, disable_drives),
        __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_set_watchdog(&control, 50u), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_set_feedback(&control, read_joint, NULL), __FILE__,
        __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_set_current_pose(&control, &mock->measured_position, 1u),
        __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_arm(&control), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_move_joint(&control, 0u, 10000, 100u), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_move_joint(&control, 0u, 0, 100u), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_update(&control, 0u), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_update(&control, 50u), __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_TIMEOUT == kct_motion_control_system_update(&control, 101u), __FILE__, __LINE__);
    recover_motion(&control);

    // Inject excessive tracking error while idle, then a failed actuator write.
    mock->measured_position += 101;
    kct_unit_test_check(ESP_ERR_INVALID_STATE == kct_motion_control_system_update(&control, 200u), __FILE__, __LINE__);
    recover_motion(&control);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_move_joint(&control, 0u, 0, 100u), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_update(&control, 300u), __FILE__, __LINE__);
    mock->write_result = ESP_FAIL;
    kct_unit_test_check(ESP_FAIL == kct_motion_control_system_update(&control, 350u), __FILE__, __LINE__);
    mock->write_result = ESP_OK;
    recover_motion(&control);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_emergency_stop(&control), __FILE__, __LINE__);
    kct_unit_test_check(!mock->drives_enabled, __FILE__, __LINE__);
    kct_unit_test_check(KCT_MOTION_STATE_FAULT == kct_motion_control_system_get_state(&control), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_deinitialize(&control), __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_motion_faults();
    return 0;
}

// End of file.
