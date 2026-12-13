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

typedef int spi_host_device_t;
typedef struct kct_mock_spi_device *spi_device_handle_t;

typedef struct {
    int unused;
} spi_transaction_ext_t;

// End of file.
