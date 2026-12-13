///
/// @file kct_timers_deadline_test.c
///
/// @brief 
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_timers.h"
#include "kct_unit_test_check.h"
#define CHECK(x) kct_unit_test_check((x), __FILE__, __LINE__)
int main(void)
{
    CHECK(kct_timer_next_deadline(100, 99, 10) == 100);
    CHECK(kct_timer_next_deadline(100, 100, 10) == 110);
    CHECK(kct_timer_next_deadline(100, 139, 10) == 140);
    CHECK(kct_timer_next_deadline(100, 140, 10) == 150);
    CHECK(kct_timer_next_deadline(100, 200, 0) == UINT64_MAX);
    CHECK(kct_timer_next_deadline(UINT64_MAX - 2, UINT64_MAX - 1, 10) == UINT64_MAX);
    uint64_t next = 100;
    for(unsigned i = 0; i < 1000; i++) {
        next = kct_timer_next_deadline(next, next + 3, 10);
        CHECK(next == 100 + (i + 1) * 10);
    }
    return 0;
}

// End of file.
