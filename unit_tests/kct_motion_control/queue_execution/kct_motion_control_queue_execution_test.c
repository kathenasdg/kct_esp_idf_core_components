///
/// @file kct_motion_control_queue_execution_test.c
///
/// @brief Verify bounded queue execution, interpolation and clock wraparound.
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
    int32_t last_written_position;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture;
    return &fixture;
}

/// @brief Capture the position commanded to the simulated joint.
static esp_err_t write_joint(size_t index, int32_t position_millidegrees)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(index == 0u && mock->drives_enabled, __FILE__, __LINE__);
    mock->last_written_position = position_millidegrees;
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

/// @brief Check FIFO order, full-queue rejection and reuse of the consumed slot.
static void test_queue_execution(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_motion_control_system control = {0};
    const kct_motion_joint_configuration joint =
    {
        .minimum_millidegrees = -90000,
        .maximum_millidegrees = 90000,
        .maximum_speed_millidegrees_per_second = 1000000,
        .maximum_acceleration_millidegrees_per_second_squared = 20000000
    };
    const int32_t initial_position = 0;
    kct_unit_test_check(ESP_OK ==
            kct_motion_control_system_initialize_with_queue_capacity(&control, &joint, 1u, write_joint, enable_drives,
                disable_drives, 2u),
        __FILE__, __LINE__);
    kct_unit_test_check(!mock->drives_enabled, __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_STATE == kct_motion_control_system_arm(&control), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_set_current_pose(&control, &initial_position, 1u), __FILE__,
        __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_arm(&control), __FILE__, __LINE__);

    kct_unit_test_check(ESP_ERR_INVALID_ARG == kct_motion_control_system_move_joint(&control, 0u, 90001, 100u),
        __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_ARG == kct_motion_control_system_move_joint(&control, 0u, 10000, 19u), __FILE__,
        __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_move_joint(&control, 0u, 10000, 100u), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_move_joint(&control, 0u, -10000, 100u), __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_NO_MEM == kct_motion_control_system_move_joint(&control, 0u, 0, 100u), __FILE__,
        __LINE__);

    // Start just before the 32-bit millisecond clock rolls over.
    const uint32_t start = UINT32_MAX - 25u;
    kct_unit_test_check(ESP_OK == kct_motion_control_system_update(&control, start), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_move_joint(&control, 0u, 0, 100u), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_update(&control, start + 50u), __FILE__, __LINE__);
    kct_unit_test_check(mock->last_written_position == 5000, __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_update(&control, start + 100u), __FILE__, __LINE__);
    kct_unit_test_check(mock->last_written_position == 10000, __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_update(&control, start + 101u), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_update(&control, start + 201u), __FILE__, __LINE__);
    kct_unit_test_check(mock->last_written_position == -10000, __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_update(&control, start + 202u), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_update(&control, start + 302u), __FILE__, __LINE__);
    kct_unit_test_check(mock->last_written_position == 0, __FILE__, __LINE__);
    kct_unit_test_check(KCT_MOTION_STATE_READY == kct_motion_control_system_get_state(&control), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_motion_control_system_deinitialize(&control), __FILE__, __LINE__);
    kct_unit_test_check(!mock->drives_enabled && control.storage == NULL, __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_queue_execution();
    return 0;
}

// End of file.
