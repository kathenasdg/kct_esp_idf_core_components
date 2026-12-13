///
/// @file kct_motion_control_timed_update_test.c
///
/// @brief 
///
/// License: GPL-3.0-or-later
///

#include "kct_motion_control_timed.h"
#include "kct_unit_test_check.h"

#define CHECK(x) kct_unit_test_check((x), __FILE__, __LINE__)
struct kct_timer { int unused; };
static struct kct_timer timer;
static uint64_t now;
static bool fail_wait;
static unsigned updates, stops;
static uint32_t last_ms;
uint64_t kct_timer_now(void) { return now; }
esp_err_t kct_timer_wait_until(kct_timer *t, uint64_t deadline)
{
    CHECK(t == &timer);
    if(fail_wait) return ESP_ERR_TIMEOUT;
    if(now < deadline) now = deadline;
    return ESP_OK;
}

esp_err_t kct_motion_control_system_update(kct_motion_control_system *c, uint32_t ms)
{
    CHECK(c != NULL); updates++; last_ms = ms; now += 2500; return ESP_OK;
}

esp_err_t kct_motion_control_system_emergency_stop(kct_motion_control_system *c)
{
    CHECK(c != NULL); stops++; c->state = KCT_MOTION_STATE_FAULT; return ESP_OK;
}
int main(void)
{
    kct_motion_control_system c = { .state = KCT_MOTION_STATE_READY, .maximum_tick_gap_milliseconds = 10u };
    uint64_t deadline = 10000;
    CHECK(kct_motion_control_system_update_timed(&c, &timer, &deadline, 5000) == ESP_OK);
    CHECK(updates == 1 && last_ms == 10 && deadline == 15000);
    now = 33000;
    CHECK(kct_motion_control_system_update_timed(&c, &timer, &deadline, 5000) == ESP_OK);
    CHECK(updates == 2 && last_ms == 33 && deadline == 40000);
    CHECK(kct_motion_control_system_update_timed(&c, &timer, &deadline, 20000) == ESP_ERR_INVALID_ARG);
    fail_wait = true;
    CHECK(kct_motion_control_system_update_timed(&c, &timer, &deadline, 5000) == ESP_ERR_TIMEOUT);
    CHECK(updates == 2 && stops == 1 && c.state == KCT_MOTION_STATE_FAULT);
    return 0;
}

// End of file.
