///
/// @file kct_storage_controllers_file_common.h
///
/// @brief Shared bounded filesystem operations for mounted volumes.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include <stdbool.h>
#include <stdio.h>

#include "esp_err.h"

esp_err_t kct_storage_controllers_file_make_path(const char *mount_point, const char *filename,
    char *path, size_t capacity);

/// @brief Write the validated text and close the already opened file.
/// @note Consumes a non-NULL FILE even on invalid arguments or I/O failure.
esp_err_t kct_storage_controllers_file_write_text(FILE *file, const char *contents, size_t length,
    bool flush);

/// @brief Read into a validated nonempty buffer and close the already opened file.
/// @note Consumes a non-NULL FILE even on invalid arguments or I/O failure.
/// @param strict_close Clear output and prefer a close error, as in the SD card API.
esp_err_t kct_storage_controllers_file_read_text(FILE *file, char *contents, size_t capacity,
    bool strict_close);

// End of file.
