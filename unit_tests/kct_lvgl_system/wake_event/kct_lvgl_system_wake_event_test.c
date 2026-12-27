///
/// @file kct_lvgl_system_wake_event_test.c
///
/// @brief Verify binary wake-event ownership, signal coalescing and bounded waits.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_lvgl_system_events.h"

typedef struct
{
    struct kct_mock_semaphore semaphore_instance;
    bool allocation_fails;
    bool semaphore_live;
    bool pending_signal;
    unsigned int delete_count;
    unsigned int consumed_signals;
    TickType_t last_wait_ticks;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture;
    return &fixture;
}

/// @brief Provide one simulated binary semaphore with deterministic nonblocking behaviour.
SemaphoreHandle_t xSemaphoreCreateBinary(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    if(mock->allocation_fails)
    {
        return NULL;
    }
    kct_unit_test_check(!mock->semaphore_live, __FILE__, __LINE__);
    mock->semaphore_live = true;
    mock->pending_signal = false;
    return &mock->semaphore_instance;
}

int xSemaphoreGive(SemaphoreHandle_t semaphore)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(mock->semaphore_live && semaphore == &mock->semaphore_instance, __FILE__, __LINE__);
    if(mock->pending_signal)
    {
        return pdFALSE;
    }
    mock->pending_signal = true;
    return pdTRUE;
}

BaseType_t xSemaphoreGiveFromISR(SemaphoreHandle_t semaphore, BaseType_t *woken)
{
    const int result = xSemaphoreGive(semaphore);
    *woken = result == pdTRUE ? pdTRUE : pdFALSE;
    return result;
}

int xSemaphoreTake(SemaphoreHandle_t semaphore, TickType_t ticks)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(mock->semaphore_live && semaphore == &mock->semaphore_instance, __FILE__, __LINE__);
    mock->last_wait_ticks = ticks;
    if(!mock->pending_signal)
    {
        return pdFALSE;
    }
    mock->pending_signal = false;
    mock->consumed_signals++;
    return pdTRUE;
}

void vSemaphoreDelete(SemaphoreHandle_t semaphore)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(mock->semaphore_live && semaphore == &mock->semaphore_instance, __FILE__, __LINE__);
    mock->semaphore_live = false;
    mock->delete_count++;
}

/// @brief Validate creation failures, repeated signals, timeout clamping and teardown.
static void test_wake_event(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_lvgl_system_event event = {0};
    kct_unit_test_check(ESP_ERR_INVALID_ARG == kct_lvgl_system_event_initialize(NULL), __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_STATE == kct_lvgl_system_event_wait(&event, 0u), __FILE__, __LINE__);
    kct_lvgl_system_event_signal(NULL);
    kct_lvgl_system_event_signal(&event);
    mock->allocation_fails = true;
    kct_unit_test_check(ESP_ERR_NO_MEM == kct_lvgl_system_event_initialize(&event), __FILE__, __LINE__);
    kct_unit_test_check(event.semaphore == NULL, __FILE__, __LINE__);
    mock->allocation_fails = false;
    kct_unit_test_check(ESP_OK == kct_lvgl_system_event_initialize(&event), __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_STATE == kct_lvgl_system_event_initialize(&event), __FILE__, __LINE__);
    kct_lvgl_system_event_signal(&event);
    kct_lvgl_system_event_signal(&event);
    kct_unit_test_check(ESP_OK == kct_lvgl_system_event_wait(&event, 0u), __FILE__, __LINE__);
    kct_unit_test_check(mock->consumed_signals == 1u && mock->last_wait_ticks == 0u, __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_lvgl_system_event_wait(&event, 2000u), __FILE__, __LINE__);
    kct_unit_test_check(
        mock->consumed_signals == 1u && mock->last_wait_ticks == pdMS_TO_TICKS(1000u), __FILE__, __LINE__);
    bool signalled = true;
    kct_unit_test_check(ESP_OK == kct_lvgl_system_event_wait_signal(&event, 2u, &signalled) && !signalled, __FILE__,
        __LINE__);
    kct_unit_test_check(kct_lvgl_system_event_signal_from_isr(&event), __FILE__, __LINE__);
    kct_unit_test_check(!kct_lvgl_system_event_signal_from_isr(&event), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_lvgl_system_event_wait_signal(&event, 2u, &signalled) && signalled, __FILE__,
        __LINE__);
    kct_lvgl_system_event_deinitialize(&event);
    kct_lvgl_system_event_deinitialize(&event);
    kct_unit_test_check(mock->delete_count == 1u && event.semaphore == NULL, __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_lvgl_system_event_initialize(&event), __FILE__, __LINE__);
    kct_lvgl_system_event_deinitialize(&event);
    kct_unit_test_check(mock->delete_count == 2u, __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_wake_event();
    return 0;
}

// End of file.
