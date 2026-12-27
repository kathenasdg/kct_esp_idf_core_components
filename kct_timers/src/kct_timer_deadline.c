///
/// @file kct_timer_deadline.c
///
/// @brief Calculate the next periodic deadline, skipping missed periods and guarding against overflow.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_timers.h"

uint64_t kct_timer_next_deadline(uint64_t deadline, uint64_t now, uint64_t period)
{
    if(period == 0u)
    {
        return UINT64_MAX;
    }

    if(deadline > now)
    {
        return deadline;
    }

    const uint64_t remainder = (now - deadline) % period;
    const uint64_t delay = period - remainder;

    return delay > UINT64_MAX - now ? UINT64_MAX : now + delay;
}

// End of file.
