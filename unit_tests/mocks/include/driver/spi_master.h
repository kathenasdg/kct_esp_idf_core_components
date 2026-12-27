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

// Only the fields and flags used by the serial display transports are modelled.
enum
{
    SPI2_HOST = 1,
    SPI3_HOST = 2,
    SPI_DMA_CH_AUTO = 3,
    SPI_DEVICE_HALFDUPLEX = 1u,
    SPI_TRANS_USE_TXDATA = 1u,
    SPI_TRANS_CS_KEEP_ACTIVE = 2u,
    SPI_TRANS_MODE_QIO = 4u,
    SPI_TRANS_VARIABLE_CMD = 8u,
    SPI_TRANS_VARIABLE_ADDR = 16u,
    SPI_TRANS_DMA_BUFFER_ALIGN_MANUAL = 32u
};

typedef struct
{
    int mosi_io_num;
    int miso_io_num;
    int sclk_io_num;
    int quadwp_io_num;
    int quadhd_io_num;
    int max_transfer_sz;
} spi_bus_config_t;

typedef struct
{
    int clock_speed_hz;
    int mode;
    int spics_io_num;
    int queue_size;
    uint8_t command_bits;
    uint32_t flags;
} spi_device_interface_config_t;

typedef struct
{
    uint32_t flags;
    uint16_t cmd;
    uint64_t addr;
    size_t length;

    union
    {
        const void *tx_buffer;
        uint8_t tx_data[4];
    };
} spi_transaction_t;

typedef struct
{
    spi_transaction_t base;
    uint8_t command_bits;
    uint8_t address_bits;
} spi_transaction_ext_t;

esp_err_t spi_bus_initialize(spi_host_device_t host, const spi_bus_config_t *configuration, int dma_channel);

esp_err_t spi_bus_add_device(spi_host_device_t host, const spi_device_interface_config_t *configuration,
    spi_device_handle_t *device);

esp_err_t spi_bus_remove_device(spi_device_handle_t device);

esp_err_t spi_bus_free(spi_host_device_t host);

esp_err_t spi_device_acquire_bus(spi_device_handle_t device, TickType_t timeout_ticks);

void spi_device_release_bus(spi_device_handle_t device);

esp_err_t spi_device_polling_transmit(spi_device_handle_t device, spi_transaction_t *transaction);

esp_err_t spi_device_queue_trans(spi_device_handle_t device, spi_transaction_t *transaction, TickType_t timeout_ticks);

esp_err_t spi_device_get_trans_result(spi_device_handle_t device, spi_transaction_t **transaction,
    TickType_t timeout_ticks);

// End of file.
