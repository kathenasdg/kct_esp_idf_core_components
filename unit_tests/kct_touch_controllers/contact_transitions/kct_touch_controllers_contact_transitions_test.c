///
/// @file kct_touch_controllers_contact_transitions_test.c
///
/// @brief Verify contact replacement, debounce interruption and default filtering.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_touch_controllers.h"

/// @brief Reject interrupted release samples and restart debounce when contact identity changes.
static void test_contact_transitions(void)
{
    kct_touch_controllers_filter_state state = {0};
    const kct_touch_controllers_filter_configuration configuration =
    {
        .stable_sample_count = 2u,
        .minimum_movement_pixels = 3u
    };
    kct_touch_controllers_point point =
    {
        .is_pressed = true,
        .contact_identifier = 1u,
        .x_position = 20u,
        .y_position = 30u
    };
    kct_touch_controllers_event event;
    kct_unit_test_check(ESP_OK == kct_touch_controllers_get_filtered_event(&state, &configuration, &point, 1u, &event),
        __FILE__, __LINE__);
    kct_unit_test_check(event == KCT_TOUCH_CONTROLLERS_EVENT_NONE, __FILE__, __LINE__);
    point.contact_identifier = 2u;
    kct_unit_test_check(ESP_OK == kct_touch_controllers_get_filtered_event(&state, &configuration, &point, 1u, &event),
        __FILE__, __LINE__);
    kct_unit_test_check(event == KCT_TOUCH_CONTROLLERS_EVENT_NONE, __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_touch_controllers_get_filtered_event(&state, &configuration, &point, 1u, &event),
        __FILE__, __LINE__);
    kct_unit_test_check(event == KCT_TOUCH_CONTROLLERS_EVENT_PRESS, __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_touch_controllers_get_filtered_event(&state, &configuration, NULL, 0u, &event),
        __FILE__, __LINE__);
    kct_unit_test_check(event == KCT_TOUCH_CONTROLLERS_EVENT_NONE, __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_touch_controllers_get_filtered_event(&state, &configuration, &point, 1u, &event),
        __FILE__, __LINE__);
    kct_unit_test_check(event == KCT_TOUCH_CONTROLLERS_EVENT_NONE, __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_touch_controllers_get_filtered_event(&state, &configuration, NULL, 0u, &event),
        __FILE__, __LINE__);
    kct_unit_test_check(event == KCT_TOUCH_CONTROLLERS_EVENT_NONE, __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_touch_controllers_get_filtered_event(&state, &configuration, NULL, 0u, &event),
        __FILE__, __LINE__);
    kct_unit_test_check(event == KCT_TOUCH_CONTROLLERS_EVENT_RELEASE, __FILE__, __LINE__);

    // Null configuration selects immediate contact reporting and a one-pixel threshold.
    kct_unit_test_check(ESP_OK == kct_touch_controllers_get_filtered_event(&state, NULL, &point, 1u, &event), __FILE__,
        __LINE__);
    kct_unit_test_check(event == KCT_TOUCH_CONTROLLERS_EVENT_PRESS, __FILE__, __LINE__);
    point.y_position--;
    kct_unit_test_check(ESP_OK == kct_touch_controllers_get_filtered_event(&state, NULL, &point, 1u, &event), __FILE__,
        __LINE__);
    kct_unit_test_check(event == KCT_TOUCH_CONTROLLERS_EVENT_MOVE, __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_ARG == kct_touch_controllers_get_filtered_event(&state, NULL, NULL, 1u, &event),
        __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_contact_transitions();
    return 0;
}

// End of file.
