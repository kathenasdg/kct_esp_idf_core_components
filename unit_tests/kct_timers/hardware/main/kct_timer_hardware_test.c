///
/// @file kct_timer_hardware_test.c
///
/// @brief Measure ESP Timer and GPTimer timing on hardware and check timer resource usage.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_heap_caps.h"

#include "kct_timers.h"

static const unsigned int sample_count = 200u;
static const uint32_t period_microseconds = 5000u;

static esp_err_t measure(kct_timer_backend backend, uint64_t *samples)
{
    kct_timer *timer = NULL;
    esp_err_t result = kct_timer_create(&timer, backend);
    if(result == ESP_OK)
    {
        uint64_t deadline = kct_timer_now() + period_microseconds;
        uint64_t maximum = 0u, total = 0u;
        unsigned int missed = 0u;
        for(unsigned int i = 0; i < sample_count; i++)
        {
            result = kct_timer_wait_until(timer, deadline);
            if(result != ESP_OK)
            {
                break;
            }
            const uint64_t now = kct_timer_now();
            samples[i] = now - deadline;
            if(samples[i] > maximum)
            {
                maximum = samples[i];
            }
            total += samples[i];
            const uint64_t next = kct_timer_next_deadline(deadline, now, period_microseconds);
            missed += (unsigned int)((next - deadline) / period_microseconds - 1u);
            deadline = next;
        }
        if(result == ESP_OK)
        {
            printf("%s: %u samples, mean late=%" PRIu64 " microseconds, max late=%" PRIu64 " microseconds, missed=%u\n",
                backend == KCT_TIMER_ESP ? "ESP Timer" : "GPTimer", sample_count, total / sample_count, maximum,
                missed);
        }
    }

    const esp_err_t cleanup = kct_timer_delete(&timer);
    if(cleanup != ESP_OK)
    {
        printf("Timer cleanup error: %d\n", (int)cleanup);
    }
    return result == ESP_OK ? cleanup : result;
}

static void test_resources(void)
{
    // ESP32-S3 has four Timer Group timers. Keep the test bounded on other targets.
    kct_timer *timers[8] = {0};
    unsigned int created = 0u;
    for(; created < 8u; created++)
    {
        const esp_err_t result = kct_timer_create(&timers[created], KCT_TIMER_GP);
        if(result != ESP_OK)
        {
            printf("GPTimer allocation stopped after %u handles: %d\n", created, (int)result);
            break;
        }
    }
    bool cleanup_ok = true;
    for(unsigned int i = 0u; i < 8u; i++)
    {
        const esp_err_t result = kct_timer_delete(&timers[i]);
        if(result != ESP_OK)
        {
            cleanup_ok = false;
            printf("Resource cleanup error: %d\n", (int)result);
        }
    }

    if(cleanup_ok && created != 0u)
    {
        kct_timer *retry = NULL;
        const esp_err_t result = kct_timer_create(&retry, KCT_TIMER_GP);
        const esp_err_t cleanup = kct_timer_delete(&retry);
        printf("GPTimer reuse: create=%d, delete=%d\n", (int)result, (int)cleanup);
    }
}

// GPTimer creation, use and teardown happen on one pinned owner task.
static void test_task(void *arg)
{
    (void)arg;
    uint64_t *samples = heap_caps_malloc(sample_count * sizeof(*samples), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    bool psram = samples != NULL;
    if(samples == NULL)
    {
        samples = heap_caps_malloc(sample_count * sizeof(*samples), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    }

    if(samples != NULL)
    {
        printf("Timing samples in %s\n", psram ? "PSRAM" : "internal RAM");
        const esp_err_t shared = measure(KCT_TIMER_ESP, samples);
        const esp_err_t dedicated = measure(KCT_TIMER_GP, samples);
        printf("Alarm tests: ESP Timer=%d, GPTimer=%d\n", (int)shared, (int)dedicated);
        heap_caps_free(samples);
        test_resources();
    }
    else
    {
        printf("FAIL: timing sample allocation\n");
    }
    vTaskDelete(NULL);
}

void app_main(void)
{
    if(xTaskCreatePinnedToCore(test_task, "timer_test", 4096, NULL, 5, NULL, 0) != pdPASS)
    {
        printf("FAIL: timer owner task creation\n");
    }
}

// End of file.
