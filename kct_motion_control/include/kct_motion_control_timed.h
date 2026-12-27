///
/// @file kct_motion_control_timed.h
///
/// @brief Declare the timer-driven motion update and its deadline and watchdog requirements.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include "kct_motion_control.h"
#include "kct_timers.h"

/// @brief Wait for one update deadline and run motion control on the owner task.
/// @param deadline Next absolute time in microseconds; initialise to kct_timer_now().
/// @param period_microseconds Update interval, 1000 to 1000000 microseconds (5000 is a starting point).
/// @details Use one clock from the first update; do not mix with external timestamps. Missed periods are skipped. The
/// existing watchdog receives actual elapsed time. A timer error requests an emergency stop. This is not an independent
/// safety watchdog.
esp_err_t kct_motion_control_system_update_timed(kct_motion_control_system *control, kct_timer *timer,
    uint64_t *deadline, uint32_t period_microseconds);

// End of file.
