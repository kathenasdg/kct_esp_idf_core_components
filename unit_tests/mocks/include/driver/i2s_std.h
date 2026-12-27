///
/// @file i2s_std.h
///
/// @brief Host-only I2S channel and standard-mode interfaces.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

// Test fixture only. Do not include this header in firmware builds.

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "esp_err.h"

typedef struct kct_mock_i2s_channel
{
    unsigned int identifier;
} *i2s_chan_handle_t;

typedef struct
{
    int data_bit_width;
    int slot_mode;
} i2s_std_slot_config_t;

typedef struct
{
    uint32_t sample_rate_hz;
} i2s_std_clk_config_t;

typedef struct
{
    int port;
    int role;
    int dma_frame_num;
    int dma_desc_num;
    bool auto_clear_after_cb;
} i2s_chan_config_t;

typedef struct
{
    i2s_std_clk_config_t clk_cfg;
    i2s_std_slot_config_t slot_cfg;

    struct
    {
        int mclk;
        int bclk;
        int ws;
        int dout;
        int din;

        struct
        {
            bool mclk_inv;
            bool bclk_inv;
            bool ws_inv;
        } invert_flags;
    } gpio_cfg;
} i2s_std_config_t;

enum
{
    I2S_DATA_BIT_WIDTH_16BIT = 16,
    I2S_DATA_BIT_WIDTH_32BIT = 32,
    I2S_SLOT_MODE_MONO = 1,
    I2S_SLOT_MODE_STEREO = 2,
    I2S_ROLE_MASTER = 0,
    I2S_GPIO_UNUSED = -1
};

// Preserve SDK call names while using typed functions in the host fixture.
static inline i2s_std_slot_config_t I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(int bits, int mode)
{
    return (i2s_std_slot_config_t){.data_bit_width = bits, .slot_mode = mode};
}

static inline i2s_chan_config_t I2S_CHANNEL_DEFAULT_CONFIG(int port, int role)
{
    return (i2s_chan_config_t){.port = port, .role = role};
}

static inline i2s_std_clk_config_t I2S_STD_CLK_DEFAULT_CONFIG(uint32_t rate)
{
    return (i2s_std_clk_config_t){.sample_rate_hz = rate};
}

esp_err_t i2s_new_channel(const i2s_chan_config_t *configuration, i2s_chan_handle_t *transmit_channel,
    i2s_chan_handle_t *receive_channel);

esp_err_t i2s_channel_init_std_mode(i2s_chan_handle_t channel, const i2s_std_config_t *configuration);

esp_err_t i2s_channel_enable(i2s_chan_handle_t channel);

esp_err_t i2s_channel_disable(i2s_chan_handle_t channel);

esp_err_t i2s_del_channel(i2s_chan_handle_t channel);

esp_err_t i2s_channel_write(i2s_chan_handle_t channel, const uint8_t *buffer, size_t byte_count,
    size_t *transferred_bytes, uint32_t timeout);

esp_err_t i2s_channel_read(i2s_chan_handle_t channel, uint8_t *buffer, size_t byte_count, size_t *transferred_bytes,
    uint32_t timeout);

// End of file.
