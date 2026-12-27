///
/// @file kct_timers.c
///
/// @brief ESP Timer and GPTimer alarm-backed waits for an owner task.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include "esp_attr.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "driver/gptimer.h"

#include "kct_timers.h"

struct kct_timer
{
    esp_timer_handle_t shared;
    gptimer_handle_t dedicated;
    SemaphoreHandle_t wake;
    StaticSemaphore_t wake_storage;
    bool enabled;
    bool running;
    bool shared_pending;
    bool unusable;
};

static void kct_timer_shared_alarm(void *arg)
{
    // The callback does not use the timer object or the owner's application data.
    (void)xSemaphoreGive((SemaphoreHandle_t)arg);
}

static bool
#ifdef IRAM_ATTR
IRAM_ATTR
#endif
kct_timer_dedicated_alarm(gptimer_handle_t timer, const gptimer_alarm_event_data_t *event,
    void *arg)
{
    (void)timer;
    (void)event;
    BaseType_t woken = pdFALSE;
    (void)xSemaphoreGiveFromISR((SemaphoreHandle_t)arg, &woken);

    return woken == pdTRUE;
}

uint64_t kct_timer_now(void)
{
    return (uint64_t)esp_timer_get_time();
}

esp_err_t kct_timer_delete(kct_timer **handle)
{
    if(handle == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    kct_timer *timer = *handle;
    if(timer == NULL)
    {
        return ESP_OK;
    }
    timer->unusable = true;

    esp_err_t result;
    if(timer->running)
    {
        result = gptimer_stop(timer->dedicated);
        if(result != ESP_OK)
        {
            return result;
        }
        timer->running = false;
    }

    if(timer->enabled)
    {
        result = gptimer_disable(timer->dedicated);
        if(result != ESP_OK)
        {
            return result;
        }
        timer->enabled = false;
    }

    if(timer->dedicated != NULL)
    {
        result = gptimer_del_timer(timer->dedicated);
        if(result != ESP_OK)
        {
            return result;
        }
        timer->dedicated = NULL;
    }

    if(timer->shared != NULL)
    {
        // After a timeout, cancel an armed alarm or collect its late signal. If the callback has not finished
        // signalling, keep the storage alive for a retry.
        if(timer->shared_pending)
        {
            result = esp_timer_stop(timer->shared);
            if(result == ESP_ERR_INVALID_STATE)
            {
                if(xSemaphoreTake(timer->wake, 0u) != pdTRUE)
                {
                    return ESP_ERR_TIMEOUT;
                }
            }
            else if(result != ESP_OK)
            {
                return result;
            }
            timer->shared_pending = false;
        }

        result = esp_timer_delete(timer->shared);
        if(result != ESP_OK)
            return result;
        timer->shared = NULL;
    }

    if(timer->wake != NULL)
    {
        vSemaphoreDelete(timer->wake);
    }
    heap_caps_free(timer);
    *handle = NULL;

    return ESP_OK;
}

esp_err_t kct_timer_create(kct_timer **handle, kct_timer_backend backend)
{
    if(handle == NULL || (backend != KCT_TIMER_ESP && backend != KCT_TIMER_GP))
    {
        return ESP_ERR_INVALID_ARG;
    }

    if(*handle != NULL)
    {
        return ESP_ERR_INVALID_STATE;
    }

    kct_timer *timer = heap_caps_calloc(1u, sizeof(*timer), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if(timer == NULL)
    {
        return ESP_ERR_NO_MEM;
    }

    *handle = timer;
    timer->wake = xSemaphoreCreateBinaryStatic(&timer->wake_storage);
    esp_err_t result = timer->wake == NULL ? ESP_ERR_NO_MEM : ESP_OK;
    if(result == ESP_OK && backend == KCT_TIMER_ESP)
    {
        const esp_timer_create_args_t configuration =
        {
            .callback = kct_timer_shared_alarm, .arg = timer->wake,
            .dispatch_method = ESP_TIMER_TASK, .name = "kct_deadline"
        };

        result = esp_timer_create(&configuration, &timer->shared);
    }
    else if(result == ESP_OK)
    {
        const gptimer_config_t configuration =
        {
            .clk_src = GPTIMER_CLK_SRC_DEFAULT, .direction = GPTIMER_COUNT_UP,
            .resolution_hz = 1000000u
        };

        result = gptimer_new_timer(&configuration, &timer->dedicated);
        uint32_t resolution = 0u;

        if(result == ESP_OK)
        {
            result = gptimer_get_resolution(timer->dedicated, &resolution);
        }

        if(result == ESP_OK && resolution != 1000000u)
        {
            result = ESP_ERR_NOT_SUPPORTED;
        }

        const gptimer_event_callbacks_t callbacks = {.on_alarm = kct_timer_dedicated_alarm};
        if(result == ESP_OK)
        {
            result = gptimer_register_event_callbacks(timer->dedicated, &callbacks, timer->wake);
        }

        if(result == ESP_OK)
        {
            result = gptimer_enable(timer->dedicated);
            timer->enabled = result == ESP_OK;
        }
    }

    if(result != ESP_OK)
    {
        (void)kct_timer_delete(handle);
    }

    return result;
}

esp_err_t kct_timer_wait_until(kct_timer *timer, uint64_t deadline)
{
    if(timer == NULL || timer->unusable)
    {
        return ESP_ERR_INVALID_STATE;
    }

    uint64_t now = kct_timer_now();
    if(deadline <= now)
    {
        return ESP_OK;
    }

    if(deadline - now > KCT_TIMER_MAX_WAIT_MICROSECONDS)
    {
        return ESP_ERR_INVALID_ARG;
    }

    do
    {
        esp_err_t result;
        const uint64_t delay = deadline - now;
        if(timer->shared != NULL)
        {
            result = esp_timer_start_once(timer->shared, delay);
            timer->shared_pending = result == ESP_OK;
        }
        else
        {
            const gptimer_alarm_config_t alarm = {.alarm_count = delay};
            result = gptimer_set_raw_count(timer->dedicated, 0u);
            if(result == ESP_OK)
            {
                result = gptimer_set_alarm_action(timer->dedicated, &alarm);
            }

            if(result == ESP_OK)
            {
                result = gptimer_start(timer->dedicated);
                timer->running = result == ESP_OK;
            }
        }

        if(result != ESP_OK)
        {
            return result;
        }

        // Give the callback 100 milliseconds of extra time; never block forever on a lost alarm.
        const TickType_t timeout = pdMS_TO_TICKS((uint32_t)((delay + 999u) / 1000u) + 100u) + 1u;
        if(xSemaphoreTake(timer->wake, timeout) != pdTRUE)
        {
            timer->unusable = true;
            return ESP_ERR_TIMEOUT;
        }
        timer->shared_pending = false;
        if(timer->running)
        {
            result = gptimer_stop(timer->dedicated);
            if(result != ESP_OK)
            {
                timer->unusable = true;
                return result;
            }
            timer->running = false;
        }
        now = kct_timer_now();
    } while(now < deadline);

    return ESP_OK;
}

esp_err_t kct_timer_wait_for(kct_timer *timer, uint32_t microseconds)
{
    if(microseconds > KCT_TIMER_MAX_WAIT_MICROSECONDS)
    {
        return ESP_ERR_INVALID_ARG;
    }

    return kct_timer_wait_until(timer, kct_timer_now() + microseconds);
}

esp_err_t kct_timer_delay_callback(void *context, uint32_t microseconds)
{
    return kct_timer_wait_for(context, microseconds);
}

// End of file.
