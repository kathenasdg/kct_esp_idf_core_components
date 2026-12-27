///
/// @file gptimer.h
///
/// @brief Declare the ESP-IDF GPTimer types and functions used by the native timer backend tests.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

typedef struct mock_gp_timer *gptimer_handle_t;

typedef struct
{
    int clk_src, direction;
    uint32_t resolution_hz;
} gptimer_config_t;

typedef struct
{
    uint64_t alarm_count;
} gptimer_alarm_event_data_t;

typedef struct
{
    bool (*on_alarm)(gptimer_handle_t, const gptimer_alarm_event_data_t *, void *);
} gptimer_event_callbacks_t;

typedef struct
{
    uint64_t alarm_count;
} gptimer_alarm_config_t;

enum
{
    GPTIMER_CLK_SRC_DEFAULT,
    GPTIMER_COUNT_UP
};

esp_err_t gptimer_new_timer(const gptimer_config_t *, gptimer_handle_t *);

esp_err_t gptimer_get_resolution(gptimer_handle_t, uint32_t *);

esp_err_t gptimer_register_event_callbacks(gptimer_handle_t, const gptimer_event_callbacks_t *, void *);

esp_err_t gptimer_enable(gptimer_handle_t);

esp_err_t gptimer_disable(gptimer_handle_t);

esp_err_t gptimer_del_timer(gptimer_handle_t);

esp_err_t gptimer_set_raw_count(gptimer_handle_t, uint64_t);

esp_err_t gptimer_set_alarm_action(gptimer_handle_t, const gptimer_alarm_config_t *);

esp_err_t gptimer_start(gptimer_handle_t);

esp_err_t gptimer_stop(gptimer_handle_t);

// End of file.
