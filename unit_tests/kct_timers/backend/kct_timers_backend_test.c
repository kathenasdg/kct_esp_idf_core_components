///
/// @file kct_timers_backend_test.c
///
/// @brief Test ESP Timer and GPTimer lifecycles, alarm delivery, timeouts and cleanup using host mocks.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <stdlib.h>
#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include "esp_timer.h"
#include "driver/gptimer.h"
#include "esp_heap_caps.h"

#include "kct_timers.h"
#include "kct_unit_test_check.h"

static uint64_t now, delay;
static bool fail_alloc, fail_start, lose_alarm, fail_create, fail_delete;
static bool shared_live, gp_live, armed, enabled, running;
static unsigned allocations;

static struct mock_esp_timer
{
    esp_timer_create_args_t config;
} shared;

static struct mock_gp_timer
{
    gptimer_event_callbacks_t callbacks;
    void *arg;
} gp;

void *heap_caps_calloc(size_t n, size_t size, uint32_t caps)
{
    kct_unit_test_check(caps == (MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT), __FILE__, __LINE__);
    if(fail_alloc)
    {
        return NULL;
    }

    allocations++;
    return calloc(n, size);
}

void heap_caps_free(void *p)
{
    kct_unit_test_check(allocations > 0, __FILE__, __LINE__);
    allocations--;
    free(p);
}

SemaphoreHandle_t xSemaphoreCreateBinaryStatic(StaticSemaphore_t *s)
{
    s->pending = 0;
    return s;
}

BaseType_t xSemaphoreGive(SemaphoreHandle_t s)
{
    s->pending = 1;
    return pdTRUE;
}

BaseType_t xSemaphoreGiveFromISR(SemaphoreHandle_t s, BaseType_t *w)
{
    *w = pdTRUE;
    return xSemaphoreGive(s);
}

void vSemaphoreDelete(SemaphoreHandle_t s)
{
    kct_unit_test_check(s != NULL, __FILE__, __LINE__);
}

BaseType_t xSemaphoreTake(SemaphoreHandle_t s, TickType_t ticks)
{
    if(!s->pending && ticks && !lose_alarm)
    {
        kct_unit_test_check(armed || running, __FILE__, __LINE__);
        now += delay + 7; // Model late task dispatch.
        if(armed)
        {
            armed = false;
            shared.config.callback(shared.config.arg);
        }
        else
        {
            kct_unit_test_check(gp.callbacks.on_alarm(&gp, NULL, gp.arg), __FILE__, __LINE__);
        }
    }

    if(!s->pending)
    {
        return pdFALSE;
    }

    s->pending = 0;
    return pdTRUE;
}

int64_t esp_timer_get_time(void)
{
    return (int64_t)now;
}

esp_err_t esp_timer_create(const esp_timer_create_args_t *c, esp_timer_handle_t *h)
{
    if(fail_create)
    {
        return ESP_ERR_NO_MEM;
    }

    kct_unit_test_check(!shared_live, __FILE__, __LINE__);
    shared.config = *c;
    shared_live = true;
    *h = &shared;
    return ESP_OK;
}

esp_err_t esp_timer_start_once(esp_timer_handle_t h, uint64_t microseconds)
{
    kct_unit_test_check(h == &shared && shared_live && !armed, __FILE__, __LINE__);

    if(fail_start)
    {
        return ESP_FAIL;
    }

    delay = microseconds;
    armed = true;
    return ESP_OK;
}

esp_err_t esp_timer_stop(esp_timer_handle_t h)
{
    kct_unit_test_check(h == &shared && shared_live, __FILE__, __LINE__);

    if(!armed)
    {
        return ESP_ERR_INVALID_STATE;
    }

    armed = false;
    return ESP_OK;
}

esp_err_t esp_timer_delete(esp_timer_handle_t h)
{
    kct_unit_test_check(h == &shared && shared_live && !armed, __FILE__, __LINE__);
    if(fail_delete)
    {
        return ESP_FAIL;
    }

    shared_live = false;
    return ESP_OK;
}

esp_err_t gptimer_new_timer(const gptimer_config_t *c, gptimer_handle_t *h)
{
    kct_unit_test_check(c->resolution_hz == 1000000, __FILE__, __LINE__);
    if(fail_create)
    {
        return ESP_ERR_NOT_FOUND;
    }

    kct_unit_test_check(!gp_live, __FILE__, __LINE__);
    gp_live = true;
    *h = &gp;
    return ESP_OK;
}

esp_err_t gptimer_get_resolution(gptimer_handle_t h, uint32_t *r)
{
    kct_unit_test_check(h == &gp, __FILE__, __LINE__);
    *r = 1000000;
    return ESP_OK;
}

esp_err_t gptimer_register_event_callbacks(gptimer_handle_t h, const gptimer_event_callbacks_t *c, void *arg)
{
    kct_unit_test_check(h == &gp && !enabled, __FILE__, __LINE__);
    gp.callbacks = *c;
    gp.arg = arg;
    return ESP_OK;
}

esp_err_t gptimer_enable(gptimer_handle_t h)
{
    kct_unit_test_check(h == &gp && !enabled, __FILE__, __LINE__);
    enabled = true;
    return ESP_OK;
}

esp_err_t gptimer_disable(gptimer_handle_t h)
{
    kct_unit_test_check(h == &gp && enabled && !running, __FILE__, __LINE__);
    enabled = false;
    return ESP_OK;
}

esp_err_t gptimer_del_timer(gptimer_handle_t h)
{
    kct_unit_test_check(h == &gp && gp_live && !enabled, __FILE__, __LINE__);

    if(fail_delete)
    {
        return ESP_FAIL;
    }

    gp_live = false;
    return ESP_OK;
}

esp_err_t gptimer_set_raw_count(gptimer_handle_t h, uint64_t c)
{
    kct_unit_test_check(h == &gp && !running && c == 0, __FILE__, __LINE__);
    return ESP_OK;
}

esp_err_t gptimer_set_alarm_action(gptimer_handle_t h, const gptimer_alarm_config_t *a)
{
    kct_unit_test_check(h == &gp && !running, __FILE__, __LINE__);
    delay = a->alarm_count;
    return ESP_OK;
}

esp_err_t gptimer_start(gptimer_handle_t h)
{
    kct_unit_test_check(h == &gp && enabled && !running, __FILE__, __LINE__);

    if(fail_start)
    {
        return ESP_FAIL;
    }

    running = true;
    return ESP_OK;
}

esp_err_t gptimer_stop(gptimer_handle_t h)
{
    kct_unit_test_check(h == &gp && running, __FILE__, __LINE__);
    running = false;
    return ESP_OK;
}

int main(void)
{
    for(int b = KCT_TIMER_ESP; b <= KCT_TIMER_GP; b++)
    {
        kct_timer *timer = NULL;
        fail_alloc = true;
        kct_unit_test_check(kct_timer_create(&timer, b) == ESP_ERR_NO_MEM && timer == NULL, __FILE__, __LINE__);
        fail_alloc = false;
        fail_create = true;
        kct_unit_test_check(kct_timer_create(&timer, b) != ESP_OK && timer == NULL && allocations == 0, __FILE__,
            __LINE__);
        fail_create = false;
        kct_unit_test_check(kct_timer_create(&timer, b) == ESP_OK, __FILE__, __LINE__);
        kct_unit_test_check(kct_timer_create(&timer, b) == ESP_ERR_INVALID_STATE, __FILE__, __LINE__);
        kct_unit_test_check(kct_timer_wait_until(timer, now) == ESP_OK, __FILE__, __LINE__);
        kct_unit_test_check(kct_timer_wait_for(timer, 1000001u) == ESP_ERR_INVALID_ARG, __FILE__, __LINE__);
        for(int i = 0; i < 100; i++)
        {
            uint64_t before = now;
            kct_unit_test_check(kct_timer_wait_for(timer, 500) == ESP_OK && now == before + 507, __FILE__, __LINE__);
        }
        fail_start = true;
        kct_unit_test_check(kct_timer_wait_for(timer, 100) == ESP_FAIL, __FILE__, __LINE__);
        fail_start = false;
        lose_alarm = true;
        kct_unit_test_check(kct_timer_wait_for(timer, 100) == ESP_ERR_TIMEOUT, __FILE__, __LINE__);
        kct_unit_test_check(kct_timer_wait_for(timer, 100) == ESP_ERR_INVALID_STATE, __FILE__, __LINE__);
        lose_alarm = false;
        fail_delete = true;
        kct_unit_test_check(kct_timer_delete(&timer) == ESP_FAIL && timer != NULL, __FILE__, __LINE__);
        fail_delete = false;
        kct_unit_test_check(kct_timer_delete(&timer) == ESP_OK && timer == NULL && allocations == 0, __FILE__,
            __LINE__);
        kct_unit_test_check(kct_timer_delete(&timer) == ESP_OK, __FILE__, __LINE__);
    }
    // Model the ESP Timer callback already selected but not yet delivered at timeout.
    kct_timer *timer = NULL;
    kct_unit_test_check(kct_timer_create(&timer, KCT_TIMER_ESP) == ESP_OK, __FILE__, __LINE__);
    lose_alarm = true;
    kct_unit_test_check(kct_timer_wait_for(timer, 100) == ESP_ERR_TIMEOUT, __FILE__, __LINE__);
    armed = false;
    kct_unit_test_check(kct_timer_delete(&timer) == ESP_ERR_TIMEOUT && timer != NULL, __FILE__, __LINE__);
    shared.config.callback(shared.config.arg);
    kct_unit_test_check(kct_timer_delete(&timer) == ESP_OK && timer == NULL && allocations == 0, __FILE__, __LINE__);
    return 0;
}

// End of file.
