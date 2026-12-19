///
/// @file FreeRTOS.h
///
/// @brief Host-only FreeRTOS types and tick constants.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

// Test fixture only. Do not include this header in firmware builds.

#pragma once

#include <stdint.h>
#include <stddef.h>

typedef int BaseType_t;

typedef uint32_t TickType_t;

typedef struct kct_mock_semaphore
{
    unsigned int identifier;
    int pending;
} StaticSemaphore_t;

typedef StaticSemaphore_t *SemaphoreHandle_t;

typedef struct kct_mock_task *TaskHandle_t;

static const TickType_t portMAX_DELAY = UINT32_MAX;

enum {
    pdFALSE = 0,
    pdTRUE = 1
};

/// @brief Convert milliseconds to ticks using the host fixture's configurable tick period.
#ifndef KCT_TEST_TICK_PERIOD_MILLISECONDS
#define KCT_TEST_TICK_PERIOD_MILLISECONDS 1u
#endif

static inline TickType_t pdMS_TO_TICKS(uint32_t milliseconds)
{
    return milliseconds / KCT_TEST_TICK_PERIOD_MILLISECONDS;
}

// End of file.
