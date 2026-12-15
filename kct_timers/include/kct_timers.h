///
/// @file kct_timers.h
///
/// @brief Owner-task timing and deadline waits using ESP Timer or GPTimer.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include <stdint.h>

#include "esp_err.h"

enum
{
    KCT_TIMER_MAX_WAIT_MICROSECONDS = 1000000
};

typedef struct kct_timer kct_timer;

typedef enum
{
    KCT_TIMER_ESP, ///< Shared ESP Timer service.
    KCT_TIMER_GP   ///< Dedicated 1 MHz GPTimer.
} kct_timer_backend;

/// @brief Return the next deadline strictly after now, without replaying missed periods.
/// @return UINT64_MAX if the period is zero or the deadline would overflow.
uint64_t kct_timer_next_deadline(uint64_t deadline, uint64_t now, uint64_t period);

/// @brief Read the monotonic ESP Timer clock in microseconds.
uint64_t kct_timer_now(void);

/// @brief Create a timer for one owner task. Set *timer to NULL before calling.
/// @note For GPTimer, use a task pinned to one core for creation, use and deletion.
/// On a driver cleanup failure the handle may remain non-NULL; retry deletion.
esp_err_t kct_timer_create(kct_timer **timer, kct_timer_backend backend);

/// @brief Wait until a monotonic deadline, at most one second ahead.
/// @details Returns immediately for a deadline that has passed. No busy wait or new task.
/// The alarm wakes the owner, which may run late. A missing alarm returns ESP_ERR_TIMEOUT. Not an independent safety watchdog.
esp_err_t kct_timer_wait_until(kct_timer *timer, uint64_t deadline);

/// @brief Wait at least the requested interval, up to one second.
esp_err_t kct_timer_wait_for(kct_timer *timer, uint32_t microseconds);

/// @brief Adapter for task-context pacing callbacks.
esp_err_t kct_timer_delay_callback(void *context, uint32_t microseconds);

/// @brief Release an idle timer. Only the owner may call this between waits.
/// @note Do not delete or suspend the owner while a wait is outstanding.
/// A timed-out alarm can require a later cleanup retry; keep the handle alive.
esp_err_t kct_timer_delete(kct_timer **timer);

// End of file.
