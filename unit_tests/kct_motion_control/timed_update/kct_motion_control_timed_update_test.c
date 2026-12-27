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

typedef struct
{
    struct kct_timer timer;
    uint64_t now;
    bool fail_wait;
    unsigned updates, stops;
    uint32_t last_milliseconds;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture;
    return &fixture;
}

uint64_t kct_timer_now(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    return mock->now;
}

esp_err_t kct_timer_wait_until(kct_timer *t, uint64_t deadline)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(t == &mock->timer, __FILE__, __LINE__);
    if(mock->fail_wait)
        return ESP_ERR_TIMEOUT;
    if(mock->now < deadline)
        mock->now = deadline;
    return ESP_OK;
}

esp_err_t kct_motion_control_system_update(kct_motion_control_system *c, uint32_t milliseconds)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(c != NULL, __FILE__, __LINE__);
    mock->updates++;
    mock->last_milliseconds = milliseconds;
    mock->now += 2500;
    return ESP_OK;
}

esp_err_t kct_motion_control_system_emergency_stop(kct_motion_control_system *c)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(c != NULL, __FILE__, __LINE__);
    mock->stops++;
    c->state = KCT_MOTION_STATE_FAULT;
    return ESP_OK;
}

int main(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_motion_control_system c = {.state = KCT_MOTION_STATE_READY, .maximum_tick_gap_milliseconds = 10u};
    uint64_t deadline = 10000;
    kct_unit_test_check(kct_motion_control_system_update_timed(&c, &mock->timer, &deadline, 5000) == ESP_OK, __FILE__,
        __LINE__);
    kct_unit_test_check(mock->updates == 1 && mock->last_milliseconds == 10 && deadline == 15000, __FILE__, __LINE__);
    mock->now = 33000;
    kct_unit_test_check(kct_motion_control_system_update_timed(&c, &mock->timer, &deadline, 5000) == ESP_OK, __FILE__,
        __LINE__);
    kct_unit_test_check(mock->updates == 2 && mock->last_milliseconds == 33 && deadline == 40000, __FILE__, __LINE__);
    kct_unit_test_check(
        kct_motion_control_system_update_timed(&c, &mock->timer, &deadline, 20000) == ESP_ERR_INVALID_ARG, __FILE__,
        __LINE__);
    mock->fail_wait = true;
    kct_unit_test_check(kct_motion_control_system_update_timed(&c, &mock->timer, &deadline, 5000) == ESP_ERR_TIMEOUT,
        __FILE__, __LINE__);
    kct_unit_test_check(
        mock->updates == 2 && mock->stops == 1 && c.state == KCT_MOTION_STATE_FAULT, __FILE__, __LINE__);
    return 0;
}

// End of file.
