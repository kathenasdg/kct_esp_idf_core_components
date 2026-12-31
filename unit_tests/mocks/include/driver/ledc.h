///
/// @file ledc.h
/// @brief Native test subset of the LEDC interface used by the motor driver.
/// License: GPL-3.0-or-later
///

#pragma once

#include <stdint.h>
#include "esp_err.h"

typedef enum { LEDC_LOW_SPEED_MODE } ledc_mode_t;
typedef enum { LEDC_CHANNEL_0, LEDC_CHANNEL_1 } ledc_channel_t;
enum { LEDC_TIMER_0 = 0, LEDC_AUTO_CLK = 0, LEDC_TIMER_10_BIT = 10 };

typedef struct
{
    ledc_mode_t speed_mode;
    int timer_num;
    unsigned duty_resolution;
    uint32_t freq_hz;
    int clk_cfg;
} ledc_timer_config_t;

typedef struct
{
    ledc_mode_t speed_mode;
    ledc_channel_t channel;
    int timer_sel;
    int gpio_num;
    uint32_t duty;
} ledc_channel_config_t;

esp_err_t ledc_timer_config(const ledc_timer_config_t *timer);
esp_err_t ledc_channel_config(const ledc_channel_config_t *channel);
esp_err_t ledc_stop(ledc_mode_t mode, ledc_channel_t channel, uint32_t idle);
esp_err_t ledc_set_duty(ledc_mode_t mode, ledc_channel_t channel, uint32_t duty);
esp_err_t ledc_update_duty(ledc_mode_t mode, ledc_channel_t channel);

// End of file.
