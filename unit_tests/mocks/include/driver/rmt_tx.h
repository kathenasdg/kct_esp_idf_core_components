///
/// @file rmt_tx.h
///
/// @brief Host-only RMT handle and operation fixtures.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "driver/gpio.h"

typedef struct mock_rmt_channel *rmt_channel_handle_t;
typedef struct mock_rmt_encoder *rmt_encoder_handle_t;
typedef struct mock_rmt_sync *rmt_sync_manager_handle_t;

enum
{
    RMT_CLK_SRC_DEFAULT = 0
};

typedef struct
{
    gpio_num_t gpio_num;
    int clk_src;
    uint32_t resolution_hz;
    size_t mem_block_symbols;
    size_t trans_queue_depth;
} rmt_tx_channel_config_t;

typedef struct
{
    int unused;
} rmt_copy_encoder_config_t;

typedef struct
{
    rmt_channel_handle_t *tx_channel_array;
    size_t array_size;
} rmt_sync_manager_config_t;

typedef struct
{
    uint32_t duration0 : 15;
    uint32_t level0 : 1;
    uint32_t duration1 : 15;
    uint32_t level1 : 1;
} rmt_symbol_word_t;

typedef struct
{
    int loop_count;

    struct
    {
        unsigned eot_level : 1;
        unsigned queue_nonblocking : 1;
    } flags;
} rmt_transmit_config_t;

esp_err_t rmt_new_tx_channel(const rmt_tx_channel_config_t *, rmt_channel_handle_t *);

esp_err_t rmt_new_copy_encoder(const rmt_copy_encoder_config_t *, rmt_encoder_handle_t *);

esp_err_t rmt_enable(rmt_channel_handle_t);

esp_err_t rmt_disable(rmt_channel_handle_t);

esp_err_t rmt_del_channel(rmt_channel_handle_t);

esp_err_t rmt_del_encoder(rmt_encoder_handle_t);

esp_err_t rmt_new_sync_manager(const rmt_sync_manager_config_t *, rmt_sync_manager_handle_t *);

esp_err_t rmt_del_sync_manager(rmt_sync_manager_handle_t);

esp_err_t rmt_sync_reset(rmt_sync_manager_handle_t);

esp_err_t rmt_transmit(rmt_channel_handle_t, rmt_encoder_handle_t, const void *, size_t, const rmt_transmit_config_t *);

esp_err_t rmt_tx_wait_all_done(rmt_channel_handle_t, int);

// End of file.
