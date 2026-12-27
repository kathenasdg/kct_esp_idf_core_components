///
/// @file kct_timers_deadline_test.c
///
/// @brief Test periodic deadline arithmetic, missed periods, zero periods and overflow.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_timers.h"
#include "kct_unit_test_check.h"

int main(void)
{
    kct_unit_test_check(kct_timer_next_deadline(100, 99, 10) == 100, __FILE__, __LINE__);
    kct_unit_test_check(kct_timer_next_deadline(100, 100, 10) == 110, __FILE__, __LINE__);
    kct_unit_test_check(kct_timer_next_deadline(100, 139, 10) == 140, __FILE__, __LINE__);
    kct_unit_test_check(kct_timer_next_deadline(100, 140, 10) == 150, __FILE__, __LINE__);
    kct_unit_test_check(kct_timer_next_deadline(100, 200, 0) == UINT64_MAX, __FILE__, __LINE__);
    kct_unit_test_check(kct_timer_next_deadline(UINT64_MAX - 2, UINT64_MAX - 1, 10) == UINT64_MAX, __FILE__, __LINE__);
    uint64_t next = 100;
    for(unsigned i = 0; i < 1000; i++)
    {
        next = kct_timer_next_deadline(next, next + 3, 10);
        kct_unit_test_check(next == 100 + (i + 1) * 10, __FILE__, __LINE__);
    }
    return 0;
}

// End of file.
