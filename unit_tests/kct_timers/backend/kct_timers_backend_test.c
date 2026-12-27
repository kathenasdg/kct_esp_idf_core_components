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

struct mock_esp_timer
{
    esp_timer_create_args_t config;
};

struct mock_gp_timer
{
    gptimer_event_callbacks_t callbacks;
    void *arg;
};

typedef struct
{
    uint64_t now, delay;
    bool fail_alloc, fail_start, lose_alarm, fail_create, fail_delete;
    bool shared_live, gp_live, armed, enabled, running;
    unsigned allocations;
    struct mock_esp_timer shared;
    struct mock_gp_timer gp;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture;
    return &fixture;
}

void *heap_caps_calloc(size_t n, size_t size, uint32_t caps)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(caps == (MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT), __FILE__, __LINE__);
    if(mock->fail_alloc)
    {
        return NULL;
    }

    mock->allocations++;
    return calloc(n, size);
}

void heap_caps_free(void *p)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(mock->allocations > 0, __FILE__, __LINE__);
    mock->allocations--;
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
    kct_test_fixture *mock = kct_get_fixture();
    if(!s->pending && ticks && !mock->lose_alarm)
    {
        kct_unit_test_check(mock->armed || mock->running, __FILE__, __LINE__);
        mock->now += mock->delay + 7; // Model late task dispatch.
        if(mock->armed)
        {
            mock->armed = false;
            mock->shared.config.callback(mock->shared.config.arg);
        }
        else
        {
            kct_unit_test_check(mock->gp.callbacks.on_alarm(&mock->gp, NULL, mock->gp.arg), __FILE__, __LINE__);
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
    kct_test_fixture *mock = kct_get_fixture();
    return (int64_t)mock->now;
}

esp_err_t esp_timer_create(const esp_timer_create_args_t *c, esp_timer_handle_t *h)
{
    kct_test_fixture *mock = kct_get_fixture();
    if(mock->fail_create)
    {
        return ESP_ERR_NO_MEM;
    }

    kct_unit_test_check(!mock->shared_live, __FILE__, __LINE__);
    mock->shared.config = *c;
    mock->shared_live = true;
    *h = &mock->shared;
    return ESP_OK;
}

esp_err_t esp_timer_start_once(esp_timer_handle_t h, uint64_t microseconds)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(h == &mock->shared && mock->shared_live && !mock->armed, __FILE__, __LINE__);

    if(mock->fail_start)
    {
        return ESP_FAIL;
    }

    mock->delay = microseconds;
    mock->armed = true;
    return ESP_OK;
}

esp_err_t esp_timer_stop(esp_timer_handle_t h)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(h == &mock->shared && mock->shared_live, __FILE__, __LINE__);

    if(!mock->armed)
    {
        return ESP_ERR_INVALID_STATE;
    }

    mock->armed = false;
    return ESP_OK;
}

esp_err_t esp_timer_delete(esp_timer_handle_t h)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(h == &mock->shared && mock->shared_live && !mock->armed, __FILE__, __LINE__);
    if(mock->fail_delete)
    {
        return ESP_FAIL;
    }

    mock->shared_live = false;
    return ESP_OK;
}

esp_err_t gptimer_new_timer(const gptimer_config_t *c, gptimer_handle_t *h)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(c->resolution_hz == 1000000, __FILE__, __LINE__);
    if(mock->fail_create)
    {
        return ESP_ERR_NOT_FOUND;
    }

    kct_unit_test_check(!mock->gp_live, __FILE__, __LINE__);
    mock->gp_live = true;
    *h = &mock->gp;
    return ESP_OK;
}

esp_err_t gptimer_get_resolution(gptimer_handle_t h, uint32_t *r)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(h == &mock->gp, __FILE__, __LINE__);
    *r = 1000000;
    return ESP_OK;
}

esp_err_t gptimer_register_event_callbacks(gptimer_handle_t h, const gptimer_event_callbacks_t *c, void *arg)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(h == &mock->gp && !mock->enabled, __FILE__, __LINE__);
    mock->gp.callbacks = *c;
    mock->gp.arg = arg;
    return ESP_OK;
}

esp_err_t gptimer_enable(gptimer_handle_t h)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(h == &mock->gp && !mock->enabled, __FILE__, __LINE__);
    mock->enabled = true;
    return ESP_OK;
}

esp_err_t gptimer_disable(gptimer_handle_t h)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(h == &mock->gp && mock->enabled && !mock->running, __FILE__, __LINE__);
    mock->enabled = false;
    return ESP_OK;
}

esp_err_t gptimer_del_timer(gptimer_handle_t h)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(h == &mock->gp && mock->gp_live && !mock->enabled, __FILE__, __LINE__);

    if(mock->fail_delete)
    {
        return ESP_FAIL;
    }

    mock->gp_live = false;
    return ESP_OK;
}

esp_err_t gptimer_set_raw_count(gptimer_handle_t h, uint64_t c)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(h == &mock->gp && !mock->running && c == 0, __FILE__, __LINE__);
    return ESP_OK;
}

esp_err_t gptimer_set_alarm_action(gptimer_handle_t h, const gptimer_alarm_config_t *a)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(h == &mock->gp && !mock->running, __FILE__, __LINE__);
    mock->delay = a->alarm_count;
    return ESP_OK;
}

esp_err_t gptimer_start(gptimer_handle_t h)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(h == &mock->gp && mock->enabled && !mock->running, __FILE__, __LINE__);

    if(mock->fail_start)
    {
        return ESP_FAIL;
    }

    mock->running = true;
    return ESP_OK;
}

esp_err_t gptimer_stop(gptimer_handle_t h)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(h == &mock->gp && mock->running, __FILE__, __LINE__);
    mock->running = false;
    return ESP_OK;
}

int main(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    for(int b = KCT_TIMER_ESP; b <= KCT_TIMER_GP; b++)
    {
        kct_timer *timer = NULL;
        mock->fail_alloc = true;
        kct_unit_test_check(kct_timer_create(&timer, b) == ESP_ERR_NO_MEM && timer == NULL, __FILE__, __LINE__);
        mock->fail_alloc = false;
        mock->fail_create = true;
        kct_unit_test_check(kct_timer_create(&timer, b) != ESP_OK && timer == NULL && mock->allocations == 0, __FILE__,
            __LINE__);
        mock->fail_create = false;
        kct_unit_test_check(kct_timer_create(&timer, b) == ESP_OK, __FILE__, __LINE__);
        kct_unit_test_check(kct_timer_create(&timer, b) == ESP_ERR_INVALID_STATE, __FILE__, __LINE__);
        kct_unit_test_check(kct_timer_wait_until(timer, mock->now) == ESP_OK, __FILE__, __LINE__);
        kct_unit_test_check(kct_timer_wait_for(timer, 1000001u) == ESP_ERR_INVALID_ARG, __FILE__, __LINE__);
        for(int i = 0; i < 100; i++)
        {
            uint64_t before = mock->now;
            kct_unit_test_check(
                kct_timer_wait_for(timer, 500) == ESP_OK && mock->now == before + 507, __FILE__, __LINE__);
        }
        mock->fail_start = true;
        kct_unit_test_check(kct_timer_wait_for(timer, 100) == ESP_FAIL, __FILE__, __LINE__);
        mock->fail_start = false;
        mock->lose_alarm = true;
        kct_unit_test_check(kct_timer_wait_for(timer, 100) == ESP_ERR_TIMEOUT, __FILE__, __LINE__);
        kct_unit_test_check(kct_timer_wait_for(timer, 100) == ESP_ERR_INVALID_STATE, __FILE__, __LINE__);
        mock->lose_alarm = false;
        mock->fail_delete = true;
        kct_unit_test_check(kct_timer_delete(&timer) == ESP_FAIL && timer != NULL, __FILE__, __LINE__);
        mock->fail_delete = false;
        kct_unit_test_check(kct_timer_delete(&timer) == ESP_OK && timer == NULL && mock->allocations == 0, __FILE__,
            __LINE__);
        kct_unit_test_check(kct_timer_delete(&timer) == ESP_OK, __FILE__, __LINE__);
    }
    // Model the ESP Timer callback already selected but not yet delivered at timeout.
    kct_timer *timer = NULL;
    kct_unit_test_check(kct_timer_create(&timer, KCT_TIMER_ESP) == ESP_OK, __FILE__, __LINE__);
    mock->lose_alarm = true;
    kct_unit_test_check(kct_timer_wait_for(timer, 100) == ESP_ERR_TIMEOUT, __FILE__, __LINE__);
    mock->armed = false;
    kct_unit_test_check(kct_timer_delete(&timer) == ESP_ERR_TIMEOUT && timer != NULL, __FILE__, __LINE__);
    mock->shared.config.callback(mock->shared.config.arg);
    kct_unit_test_check(
        kct_timer_delete(&timer) == ESP_OK && timer == NULL && mock->allocations == 0, __FILE__, __LINE__);
    return 0;
}

// End of file.
