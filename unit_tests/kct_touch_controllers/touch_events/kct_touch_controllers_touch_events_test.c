///
/// @file kct_touch_controllers_touch_events_test.c
///
/// @brief Verify touch coordinate rotation and filtered contact events.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_touch_controllers.h"

/// @brief Verify all four quarter turns and an out-of-bounds coordinate.
static void test_coordinate_rotation(void)
{
    const uint16_t expected_coordinates[4][2] =
    {
        {10, 20},
        {59, 10},
        {89, 59},
        {20, 89}
    };
    for(uint8_t quarter_turns = 0; quarter_turns < 4; quarter_turns++)
    {
        kct_touch_controllers_point point =
        {
            .x_position = 10,
            .y_position = 20
        };
        kct_unit_test_check(ESP_OK == kct_touch_controllers_transform_point(&point, 100, 80, quarter_turns), __FILE__,
            __LINE__);
        kct_unit_test_check(expected_coordinates[quarter_turns][0] == point.x_position, __FILE__, __LINE__);
        kct_unit_test_check(expected_coordinates[quarter_turns][1] == point.y_position, __FILE__, __LINE__);
    }

    kct_touch_controllers_point point =
    {
        .x_position = 100,
        .y_position = 20,
        .is_pressed = true
    };
    kct_unit_test_check(ESP_ERR_INVALID_ARG == kct_touch_controllers_transform_point(&point, 100, 80, 0), __FILE__,
        __LINE__);
}

/// @brief Verify stable press, movement and release filtering.
static void test_filtered_touch_events(void)
{
    kct_touch_controllers_point point =
    {
        .x_position = 10,
        .y_position = 20,
        .is_pressed = true
    };
    kct_touch_controllers_filter_state state = {0};
    kct_touch_controllers_filter_configuration configuration =
    {
        .stable_sample_count = 2,
        .minimum_movement_pixels = 4
    };
    kct_touch_controllers_event event;

    // Require two stable samples before reporting the first press.
    kct_unit_test_check(ESP_OK == kct_touch_controllers_get_filtered_event(&state, &configuration, &point, 1, &event),
        __FILE__, __LINE__);
    kct_unit_test_check(KCT_TOUCH_CONTROLLERS_EVENT_NONE == event, __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_touch_controllers_get_filtered_event(&state, &configuration, &point, 1, &event),
        __FILE__, __LINE__);
    kct_unit_test_check(KCT_TOUCH_CONTROLLERS_EVENT_PRESS == event, __FILE__, __LINE__);

    // Ignore movement below the configured four-pixel threshold.
    point.x_position = 13;
    kct_unit_test_check(ESP_OK == kct_touch_controllers_get_filtered_event(&state, &configuration, &point, 1, &event),
        __FILE__, __LINE__);
    kct_unit_test_check(KCT_TOUCH_CONTROLLERS_EVENT_NONE == event, __FILE__, __LINE__);

    // Report movement once the threshold is reached.
    point.x_position = 14;
    kct_unit_test_check(ESP_OK == kct_touch_controllers_get_filtered_event(&state, &configuration, &point, 1, &event),
        __FILE__, __LINE__);
    kct_unit_test_check(KCT_TOUCH_CONTROLLERS_EVENT_MOVE == event, __FILE__, __LINE__);

    // Require two stable empty samples before reporting release.
    kct_unit_test_check(ESP_OK == kct_touch_controllers_get_filtered_event(&state, &configuration, NULL, 0, &event),
        __FILE__, __LINE__);
    kct_unit_test_check(KCT_TOUCH_CONTROLLERS_EVENT_NONE == event, __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_touch_controllers_get_filtered_event(&state, &configuration, NULL, 0, &event),
        __FILE__, __LINE__);
    kct_unit_test_check(KCT_TOUCH_CONTROLLERS_EVENT_RELEASE == event, __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_coordinate_rotation();
    test_filtered_touch_events();
    return 0;
}

// End of file.
