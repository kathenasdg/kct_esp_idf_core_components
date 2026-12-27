///
/// @file kct_motion_control_two_link_kinematics_test.c
///
/// @brief Verify two-link angles and rejection of invalid targets.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <stdlib.h>

#include "kct_unit_test_check.h"
#include "kct_motion_control.h"

/// @brief Verify two-link angles and rejection of invalid targets.
static void test_two_link_kinematics(void)
{
    kct_motion_two_link limb =
    {
        .first_length_millimetres = 100,
        .second_length_millimetres = 100,
        .positive_bend = true
    };
    int32_t root_angle_millidegrees = 0;
    int32_t bend_angle_millidegrees = 0;

    // Check the positive-bend solution within ten millidegrees.
    kct_unit_test_check(ESP_OK ==
            kct_motion_control_system_solve_two_link(&limb, 100, 100, &root_angle_millidegrees,
                &bend_angle_millidegrees),
        __FILE__, __LINE__);
    kct_unit_test_check(abs(root_angle_millidegrees) <= 10, __FILE__, __LINE__);
    kct_unit_test_check(abs(bend_angle_millidegrees - 90000) <= 10, __FILE__, __LINE__);

    // Select the alternative negative-bend solution.
    limb.positive_bend = false;
    kct_unit_test_check(ESP_OK ==
            kct_motion_control_system_solve_two_link(&limb, 100, 100, &root_angle_millidegrees,
                &bend_angle_millidegrees),
        __FILE__, __LINE__);
    kct_unit_test_check(abs(root_angle_millidegrees - 90000) <= 10, __FILE__, __LINE__);
    kct_unit_test_check(abs(bend_angle_millidegrees + 90000) <= 10, __FILE__, __LINE__);

    // Reject unreachable, singular and null-input targets.
    kct_unit_test_check(ESP_ERR_INVALID_ARG ==
            kct_motion_control_system_solve_two_link(&limb, 0, 200, &root_angle_millidegrees, &bend_angle_millidegrees),
        __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_ARG ==
            kct_motion_control_system_solve_two_link(&limb, 0, 0, &root_angle_millidegrees, &bend_angle_millidegrees),
        __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_ARG ==
            kct_motion_control_system_solve_two_link(NULL, 100, 100, &root_angle_millidegrees,
                &bend_angle_millidegrees),
        __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_two_link_kinematics();
    return 0;
}

// End of file.
