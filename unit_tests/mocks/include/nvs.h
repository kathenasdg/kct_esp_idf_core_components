///
/// @file nvs.h
///
/// @brief Host-only NVS types and persistence interface.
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

typedef uint32_t nvs_handle_t;

typedef enum
{
    NVS_READONLY,
    NVS_READWRITE
} nvs_open_mode_t;

enum
{
    ESP_ERR_NVS_NOT_FOUND = 0x1102,
    ESP_ERR_NVS_TYPE_MISMATCH = 0x1103,
    ESP_ERR_NVS_INVALID_LENGTH = 0x110c
};

esp_err_t nvs_open(const char *namespace_name, nvs_open_mode_t mode, nvs_handle_t *handle);

esp_err_t nvs_get_blob(nvs_handle_t handle, const char *key, uint8_t *data, size_t *byte_count);

esp_err_t nvs_set_blob(nvs_handle_t handle, const char *key, const uint8_t *data, size_t byte_count);

esp_err_t nvs_commit(nvs_handle_t handle);

void nvs_close(nvs_handle_t handle);

// End of file.
