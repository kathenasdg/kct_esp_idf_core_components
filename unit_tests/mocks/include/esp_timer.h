///
/// @file esp_timer.h
///
/// @brief Declare the ESP Timer clock and one-shot alarm interfaces used by the native timer tests.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include <stdint.h>

#include "esp_err.h"

typedef struct mock_esp_timer *esp_timer_handle_t;

typedef struct
{
    void (*callback)(void *);
    void *arg;
    int dispatch_method;
    const char *name;
} esp_timer_create_args_t;

enum
{
    ESP_TIMER_TASK
};

int64_t esp_timer_get_time(void);

esp_err_t esp_timer_create(const esp_timer_create_args_t *, esp_timer_handle_t *);

esp_err_t esp_timer_start_once(esp_timer_handle_t, uint64_t);

esp_err_t esp_timer_stop(esp_timer_handle_t);

esp_err_t esp_timer_delete(esp_timer_handle_t);

// End of file.
