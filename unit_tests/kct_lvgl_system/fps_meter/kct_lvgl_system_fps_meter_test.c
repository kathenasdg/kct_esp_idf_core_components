///
/// @file kct_lvgl_system_fps_meter_test.c
///
/// @brief Verify rendered frame counting and elapsed-time FPS calculations.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_lvgl_system_fps_meter.h"

/// @brief Verify rendered frame counting and elapsed-time FPS calculations.
static void test_fps_meter(void)
{
    kct_lvgl_system_fps_meter meter = {0};

    // Start the measurement window.
    kct_lvgl_system_fps_meter_begin(&meter, 100);
    kct_lvgl_system_fps_meter_refresh_started(&meter);
    // No render took place during this refresh.
    kct_lvgl_system_fps_meter_refresh_finished(&meter);

    // Count three rendered refreshes without counting duplicate completions.
    for(int frame_index = 0; frame_index < 3; frame_index++)
    {
        kct_lvgl_system_fps_meter_refresh_started(&meter);
        kct_lvgl_system_fps_meter_render_started(&meter);
        kct_lvgl_system_fps_meter_refresh_finished(&meter);
        // Repeated completion must not count the frame twice.
        kct_lvgl_system_fps_meter_refresh_finished(&meter);
    }

    // Do not publish before the one-second measurement interval.
    kct_unit_test_check(!kct_lvgl_system_fps_meter_finish(&meter, 500100), __FILE__, __LINE__);
    kct_unit_test_check(kct_lvgl_system_fps_meter_finish(&meter, 1500100), __FILE__, __LINE__);
    kct_unit_test_check(2u == meter.frames_per_second, __FILE__, __LINE__);
    kct_unit_test_check(kct_lvgl_system_fps_meter_finish(&meter, 2500100), __FILE__, __LINE__);
    kct_unit_test_check(0u == meter.frames_per_second, __FILE__, __LINE__);
    kct_unit_test_check(!kct_lvgl_system_fps_meter_finish(&meter, 3500100), __FILE__, __LINE__);

    // A backwards clock must reset the measurement window.
    kct_unit_test_check(!kct_lvgl_system_fps_meter_finish(&meter, 100), __FILE__, __LINE__);
    kct_unit_test_check(0u == meter.window_frames, __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_fps_meter();
    return 0;
}

// End of file.
