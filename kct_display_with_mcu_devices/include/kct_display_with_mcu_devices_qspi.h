///
/// @file kct_display_with_mcu_devices_qspi.h
///
/// @brief Private hardware-QSPI declarations for NV3041A and CO5300 displays.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

/// @note The public caller API is declared in kct_display_with_mcu_devices.h

#pragma once

#include "kct_display_with_mcu_devices.h"

/// @brief Acquire QSPI GPIO, bus and device resources for this instance.
esp_err_t kct_display_with_mcu_devices_qspi_initialize(kct_display_with_mcu_devices *display);

/// @brief Drain QSPI and release its resources, keeping the backlight dark.
esp_err_t kct_display_with_mcu_devices_qspi_deinitialize(kct_display_with_mcu_devices *display);

/// @brief Reserve the configured number of owned internal DMA buffers for faster pixel transfers.
/// @note The caller must hold the display mutex before changing buffers.
esp_err_t kct_display_with_mcu_devices_qspi_prepare_fast_buffers(
    kct_display_with_mcu_devices *display);

/// @brief Release owned QSPI DMA buffers after transfers have completed.
void kct_display_with_mcu_devices_qspi_release_fast_buffers(kct_display_with_mcu_devices *display);

/// @brief Send a command and optional borrowed parameter bytes.
/// @note The caller must serialize transfers and buffer changes using the
/// display mutex (or exclusive ownership during initialisation).
esp_err_t kct_display_with_mcu_devices_qspi_write_command(kct_display_with_mcu_devices *display,
    uint8_t command, const uint8_t *data_bytes, size_t data_size);

/// @brief Continue the current QSPI pixel stream without a fresh command.
esp_err_t kct_display_with_mcu_devices_qspi_write_data(kct_display_with_mcu_devices *display,
    const uint8_t *data_bytes, size_t data_size);

/// @brief Write repeated RGB565 pixels using four QSPI data lines.
esp_err_t kct_display_with_mcu_devices_qspi_fill_pixels(kct_display_with_mcu_devices *display,
    uint16_t pixel_colour, uint32_t pixel_count);

/// @brief Stream borrowed RGB565 values in one continuous QSPI transaction.
/// @details Chip select stays asserted across all DMA blocks.
esp_err_t kct_display_with_mcu_devices_qspi_write_rgb565(kct_display_with_mcu_devices *display,
    const uint16_t *pixel_colours, size_t pixel_count);

// Private async helpers: caller holds the display mutex throughout each call.
esp_err_t kct_display_with_mcu_devices_qspi_async_validate(kct_display_with_mcu_devices *display,
    const uint8_t *wire_pixels, size_t wire_bytes);

esp_err_t kct_display_with_mcu_devices_qspi_async_submit(kct_display_with_mcu_devices *display,
    const uint8_t *wire_pixels, size_t wire_bytes, kct_display_with_mcu_devices_transfer *transfer);

esp_err_t kct_display_with_mcu_devices_qspi_async_wait(kct_display_with_mcu_devices *display,
    TickType_t timeout_ticks);

// End of file.
