///
/// @file i2c_master.h
///
/// @brief Host-only I2C bus and device interfaces.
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

typedef struct kct_mock_i2c_bus
{
    unsigned int identifier;
} *i2c_master_bus_handle_t;

typedef struct kct_mock_i2c_device
{
    unsigned int identifier;
} *i2c_master_dev_handle_t;

typedef int i2c_port_num_t;

enum
{
    I2C_ADDR_BIT_LEN_7 = 0,
    I2C_NUM_0 = 0,
    I2C_NUM_1 = 1,
    I2C_CLK_SRC_DEFAULT = 0
};

typedef struct
{
    int dev_addr_length;
    uint16_t device_address;
    uint32_t scl_speed_hz;
} i2c_device_config_t;

typedef struct
{
    int i2c_port;
    int sda_io_num;
    int scl_io_num;
    int clk_source;
    int glitch_ignore_cnt;

    struct
    {
        bool enable_internal_pullup;
    } flags;
} i2c_master_bus_config_t;

esp_err_t i2c_master_transmit_receive(i2c_master_dev_handle_t device, const uint8_t *transmit_buffer,
    size_t transmit_size, uint8_t *receive_buffer, size_t receive_size, int timeout);

esp_err_t i2c_master_transmit(i2c_master_dev_handle_t device, const uint8_t *buffer, size_t byte_count, int timeout);

esp_err_t i2c_master_bus_add_device(i2c_master_bus_handle_t bus, const i2c_device_config_t *configuration,
    i2c_master_dev_handle_t *device);

esp_err_t i2c_master_bus_rm_device(i2c_master_dev_handle_t device);

esp_err_t i2c_master_probe(i2c_master_bus_handle_t bus, uint16_t address, int timeout);

esp_err_t i2c_new_master_bus(const i2c_master_bus_config_t *configuration, i2c_master_bus_handle_t *bus);

esp_err_t i2c_del_master_bus(i2c_master_bus_handle_t bus);

// End of file.
