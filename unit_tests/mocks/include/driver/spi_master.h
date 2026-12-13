///
/// @file spi_master.h
///
/// @brief Host-only SPI types required by component headers.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

// Test fixture only. Do not include this header in firmware builds.

#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"

typedef int spi_host_device_t;
typedef struct kct_mock_spi_device *spi_device_handle_t;

typedef struct {
    size_t length;
    const void *tx_buffer;
} spi_transaction_t;

typedef struct {
    spi_transaction_t base;
} spi_transaction_ext_t;

esp_err_t spi_device_queue_trans(spi_device_handle_t device, spi_transaction_t *transaction,
    TickType_t timeout_ticks);
esp_err_t spi_device_get_trans_result(spi_device_handle_t device, spi_transaction_t **transaction,
    TickType_t timeout_ticks);

// End of file.
