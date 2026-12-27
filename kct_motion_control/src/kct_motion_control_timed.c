///
/// @file kct_motion_control_timed.c
///
/// @brief Wait for a motion update deadline, advance the schedule and request an emergency stop if the wait fails.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_motion_control_timed.h"

esp_err_t kct_motion_control_system_update_timed(kct_motion_control_system *control, kct_timer *timer,
    uint64_t *deadline, uint32_t period_microseconds)
{
    if(control == NULL || timer == NULL || deadline == NULL || period_microseconds < 1000u ||
        period_microseconds > KCT_TIMER_MAX_WAIT_MICROSECONDS)
    {
        return ESP_ERR_INVALID_ARG;
    }

    if(control->state != KCT_MOTION_STATE_READY && control->state != KCT_MOTION_STATE_MOVING)
    {
        return ESP_ERR_INVALID_STATE;
    }

    if(period_microseconds > (uint64_t)control->maximum_tick_gap_milliseconds * 1000u)
    {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t result = kct_timer_wait_until(timer, *deadline);
    if(result != ESP_OK)
    {
        (void)kct_motion_control_system_emergency_stop(control);

        return result;
    }
    result = kct_motion_control_system_update(control, (uint32_t)(kct_timer_now() / 1000u));
    if(result == ESP_OK)
    {
        *deadline = kct_timer_next_deadline(*deadline, kct_timer_now(), period_microseconds);
    }

    return result;
}

// End of file.
