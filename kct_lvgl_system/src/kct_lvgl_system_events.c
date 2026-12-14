///
/// @file kct_lvgl_system_events.c
///
/// @brief LVGL owner wake and deadline waiting.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_lvgl_system_events.h"

esp_err_t kct_lvgl_system_event_initialize(kct_lvgl_system_event *event)
{
    if(event == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    if(event->semaphore != NULL)
    {
        return ESP_ERR_INVALID_STATE;
    }
    event->semaphore = xSemaphoreCreateBinary();

    return event->semaphore == NULL ? ESP_ERR_NO_MEM : ESP_OK;
}

void kct_lvgl_system_event_deinitialize(kct_lvgl_system_event *event)
{
    if(event != NULL && event->semaphore != NULL)
    {
        vSemaphoreDelete(event->semaphore);
        event->semaphore = NULL;
    }
}

void kct_lvgl_system_event_signal(kct_lvgl_system_event *event)
{
    if(event != NULL && event->semaphore != NULL)
    {
        (void)xSemaphoreGive(event->semaphore);
    }
}

bool kct_lvgl_system_event_signal_from_isr(kct_lvgl_system_event *event)
{
    BaseType_t woken = pdFALSE;
    if(event != NULL && event->semaphore != NULL)
    {
        (void)xSemaphoreGiveFromISR(event->semaphore, &woken);
    }

    return woken == pdTRUE;
}

esp_err_t kct_lvgl_system_event_wait_signal(kct_lvgl_system_event *event,
    uint32_t delay_milliseconds, bool *signalled)
{
    if(event == NULL || event->semaphore == NULL)
    {
        return ESP_ERR_INVALID_STATE;
    }

    // Bound the conversion, including when the caller supplies LV_NO_TIMER_READY.
    if(delay_milliseconds > 1000u)
    {
        delay_milliseconds = 1000u;
    }

    TickType_t ticks = pdMS_TO_TICKS(delay_milliseconds);
    if(ticks == 0u && delay_milliseconds != 0u)
    {
        ticks = 1u;
    }

    const bool received = xSemaphoreTake(event->semaphore, ticks) == pdTRUE;
    if(signalled != NULL)
    {
        *signalled = received;
    }

    return ESP_OK;
}

esp_err_t kct_lvgl_system_event_wait(kct_lvgl_system_event *event, uint32_t delay_milliseconds)
{
    return kct_lvgl_system_event_wait_signal(event, delay_milliseconds, NULL);
}

// End of file.
