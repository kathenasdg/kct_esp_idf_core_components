///
/// @file kct_motion_control_timed_update_test.c
///
/// @brief Test motion update timing, skipped deadlines, period validation and emergency stops on timer failure.
///
/// License: GPL-3.0-or-later
///

#include "kct_motion_control_timed.h"
#include "kct_unit_test_check.h"

struct kct_timer
{
    int unused;
};

static struct kct_timer timer;
static uint64_t now;
static bool fail_wait;
static unsigned updates, stops;
static uint32_t last_milliseconds;

uint64_t kct_timer_now(void)
{
    return now;
}

esp_err_t kct_timer_wait_until(kct_timer *t, uint64_t deadline)
{
    kct_unit_test_check(t == &timer, __FILE__, __LINE__);
    if(fail_wait)
        return ESP_ERR_TIMEOUT;
    if(now < deadline)
        now = deadline;
    return ESP_OK;
}

esp_err_t kct_motion_control_system_update(kct_motion_control_system *c, uint32_t milliseconds)
{
    kct_unit_test_check(c != NULL, __FILE__, __LINE__);
    updates++;
    last_milliseconds = milliseconds;
    now += 2500;
    return ESP_OK;
}

esp_err_t kct_motion_control_system_emergency_stop(kct_motion_control_system *c)
{
    kct_unit_test_check(c != NULL, __FILE__, __LINE__);
    stops++;
    c->state = KCT_MOTION_STATE_FAULT;
    return ESP_OK;
}

int main(void)
{
    kct_motion_control_system c = {.state = KCT_MOTION_STATE_READY, .maximum_tick_gap_milliseconds = 10u};
    uint64_t deadline = 10000;
    kct_unit_test_check(kct_motion_control_system_update_timed(&c, &timer, &deadline, 5000) == ESP_OK, __FILE__,
        __LINE__);
    kct_unit_test_check(updates == 1 && last_milliseconds == 10 && deadline == 15000, __FILE__, __LINE__);
    now = 33000;
    kct_unit_test_check(kct_motion_control_system_update_timed(&c, &timer, &deadline, 5000) == ESP_OK, __FILE__,
        __LINE__);
    kct_unit_test_check(updates == 2 && last_milliseconds == 33 && deadline == 40000, __FILE__, __LINE__);
    kct_unit_test_check(kct_motion_control_system_update_timed(&c, &timer, &deadline, 20000) == ESP_ERR_INVALID_ARG,
        __FILE__, __LINE__);
    fail_wait = true;
    kct_unit_test_check(kct_motion_control_system_update_timed(&c, &timer, &deadline, 5000) == ESP_ERR_TIMEOUT,
        __FILE__, __LINE__);
    kct_unit_test_check(updates == 2 && stops == 1 && c.state == KCT_MOTION_STATE_FAULT, __FILE__, __LINE__);
    return 0;
}

// End of file.
