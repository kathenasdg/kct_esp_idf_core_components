///
/// @file kct_storage_controllers_file_common.c
///
/// @brief Shared bounded filesystem operations for mounted volumes.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <string.h>

#include "kct_storage_controllers_file_common.h"

/// @brief Accept only a single filename, never a parent or absolute path.
static bool kct_storage_controllers_file_filename_is_valid(const char *name)
{
    if(name == NULL || name[0] == '\0' || name[0] == '.')
    {
        return false;
    }

    for(size_t index = 0u; name[index] != '\0'; index++)
    {
        char character = name[index];

        if(!((character >= 'a' && character <= 'z') ||
            (character >= 'A' && character <= 'Z') ||
            (character >= '0' && character <= '9') ||
            character == '_' || character == '-' || character == '.'))
        {
            return false;
        }
    }

    return true;
}

esp_err_t kct_storage_controllers_file_make_path(const char *mount_point, const char *filename,
    char *path, size_t capacity)
{
    if(mount_point == NULL || path == NULL || !kct_storage_controllers_file_filename_is_valid(filename))
    {
        return ESP_ERR_INVALID_ARG;
    }

    int written = snprintf(path, capacity, "%s/%s", mount_point, filename);
    if(written < 0)
    {
        return ESP_FAIL;
    }

    return (size_t)written >= capacity ? ESP_ERR_INVALID_SIZE : ESP_OK;
}

esp_err_t kct_storage_controllers_file_write_text(FILE *file, const char *contents, size_t length,
    bool flush)
{
    if(file == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    if(contents == NULL && length != 0u)
    {
        (void)fclose(file);
        return ESP_ERR_INVALID_ARG;
    }

    // A zero-byte write does not require an accessible source buffer.
    bool success = length == 0u || fwrite(contents, 1u, length, file) == length;
    if(success && flush)
    {
        success = fflush(file) == 0;
    }
    if(fclose(file) != 0)
    {
        success = false;
    }

    return success ? ESP_OK : ESP_FAIL;
}

esp_err_t kct_storage_controllers_file_read_text(FILE *file, char *contents, size_t capacity,
    bool strict_close)
{
    if(file == NULL || contents == NULL || capacity == 0u)
    {
        if(file != NULL)
        {
            (void)fclose(file);
        }
        return ESP_ERR_INVALID_ARG;
    }

    size_t count = fread(contents, 1u, capacity - 1u, file);
    esp_err_t result = ferror(file) ? ESP_FAIL : ESP_OK;

    if(result == ESP_OK && count == capacity - 1u)
    {
        int extra = fgetc(file);
        result = ferror(file) ? ESP_FAIL : extra != EOF ? ESP_ERR_INVALID_SIZE : ESP_OK;
    }

    if(result == ESP_OK)
    {
        contents[count] = '\0';
    }
    else
    {
        contents[0] = '\0';
    }

    if(fclose(file) != 0)
    {
        // Preserve the SD and USB APIs' existing close-error policies.
        if(strict_close)
        {
            contents[0] = '\0';
            result = ESP_FAIL;
        }
        else if(result == ESP_OK)
        {
            result = ESP_FAIL;
        }
    }

    return result;
}

// End of file.
