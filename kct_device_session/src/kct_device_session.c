///
/// @file kct_device_session.c
///
/// @brief Simple profile-based device lifetime with optional storage.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_device_session.h"
#include "kct_device_configuration.h"

/// @brief Check the declared pins before starting any requested hardware.
static esp_err_t kct_device_session_check_pins(bool sdcard)
{
    const kct_device_configuration_active_profiles profiles = kct_device_configuration_get_profiles();
    const kct_device_configuration_peripherals peripherals = {.sdcard = sdcard};
    const kct_device_configuration_validation_status status =
        kct_device_configuration_check_peripheral_pins(&profiles, peripherals, NULL);

    return status == KCT_DEVICE_CONFIGURATION_VALID ? ESP_OK : ESP_ERR_INVALID_ARG;
}

/// @brief Record a failed mount even if releasing the SPI bus also failed.
static esp_err_t kct_device_session_mount_checked(kct_device_session *session)
{
    const esp_err_t result = kct_storage_controllers_initialize_from_build_profile(&session->storage);
    session->storage_result = result;
    session->storage_ready = result == ESP_OK;
    session->storage_cleanup_needed = session->storage.sdcard.mounted || session->storage.sdcard.bus_owned;
    session->last_error = (kct_device_session_error){KCT_DEVICE_SESSION_OPERATION_STORAGE_MOUNT, result};

    return result;
}

/// @brief Configure only hardware selected by the framework's YAML profile.
esp_err_t kct_device_session_initialize_from_build_profile(kct_device_session *session, bool mount_sdcard)
{
    if(session == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    if(session->display_ready || session->display_cleanup_needed || session->storage_cleanup_needed)
    {
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t result = kct_device_session_check_pins(mount_sdcard);
    if(result != ESP_OK)
    {
        session->last_error = (kct_device_session_error){KCT_DEVICE_SESSION_OPERATION_DISPLAY_START, result};
        return result;
    }
    session->storage_result = ESP_ERR_NOT_SUPPORTED;
    session->last_error.operation = KCT_DEVICE_SESSION_OPERATION_DISPLAY_START;
    session->last_error.result = ESP_OK;

    result = kct_touch_display_and_mcu_development_devices_initialize_from_build_profile(&session->touch_display);

    // Successful startup is not the same as owning a resource. An I2C bus may remain owned after a failed
    // initialisation/cleanup attempt.
    session->display_cleanup_needed = session->touch_display.initialized ||
        session->touch_display.touch_i2c_device_registered || session->touch_display.display_initialization_attempted ||
        session->touch_display.owned_touch_i2c_bus_handle != NULL;

    if(result != ESP_OK)
    {
        // Preserve the startup error; a later session shutdown can still release any resources left by an unsuccessful
        // cleanup.
        session->last_error.result = result;

        return result;
    }
    session->display_ready = true;

    if(mount_sdcard)
    {
        // Optional storage failure does not invalidate a successful display startup.
        (void)kct_device_session_mount_checked(session);
    }

    return ESP_OK;
}

esp_err_t kct_device_session_mount_sdcard(kct_device_session *session)
{
    if(session == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    if(!session->display_ready)
    {
        return ESP_ERR_INVALID_STATE;
    }

    if(session->storage_ready)
    {
        return ESP_OK;
    }

    if(session->storage_cleanup_needed)
    {
        return ESP_ERR_INVALID_STATE;
    }

    const esp_err_t result = kct_device_session_check_pins(true);
    if(result != ESP_OK)
    {
        session->storage_result = result;
        session->last_error = (kct_device_session_error){KCT_DEVICE_SESSION_OPERATION_STORAGE_MOUNT, result};
        return result;
    }

    return kct_device_session_mount_checked(session);
}

esp_err_t kct_device_session_unmount_sdcard(kct_device_session *session)
{
    if(session == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    if(!session->storage_cleanup_needed)
    {
        return ESP_OK;
    }

    const esp_err_t result = kct_storage_controllers_deinitialize(&session->storage);
    session->last_error = (kct_device_session_error){KCT_DEVICE_SESSION_OPERATION_STORAGE_UNMOUNT, result};
    // FAT may be offline while the SPI bus still needs cleanup. An open stream can leave both active.
    session->storage_ready = result != ESP_OK && session->storage.sdcard.mounted;
    session->storage_cleanup_needed = result != ESP_OK;

    return result;
}

/// @brief Read touch contacts through the current device session.
esp_err_t kct_device_session_read_touch_points(kct_device_session *session, kct_touch_controllers_point *points,
    size_t capacity, size_t *count)
{
    if(session == NULL || !session->display_ready)
    {
        return ESP_ERR_INVALID_STATE;
    }

    return kct_touch_display_and_mcu_development_devices_read_touch_points(&session->touch_display, points, capacity,
        count);
}

/// @brief Apply a colour to the complete active display geometry.
esp_err_t kct_device_session_set_background(kct_device_session *session, uint16_t rgb565_colour)
{
    if(session == NULL || !session->display_ready)
    {
        return ESP_ERR_INVALID_STATE;
    }

    uint16_t width = 0u;
    uint16_t height = 0u;
    const esp_err_t result =
        kct_touch_display_and_mcu_development_devices_get_dimensions(&session->touch_display, &width, &height);

    if(result != ESP_OK)
    {
        return result;
    }

    if(width == 0u || height == 0u)
    {
        return ESP_ERR_INVALID_SIZE;
    }

    return kct_touch_display_and_mcu_development_devices_fill_rectangle(&session->touch_display, 0u, 0u, width - 1u,
        height - 1u, rgb565_colour);
}

/// @brief Read the current storage state without probing the SPI bus.
bool kct_device_session_storage_is_ready(const kct_device_session *session)
{
    return session != NULL && session->storage_ready;
}

/// @brief Copy the small stage/error report into application-owned memory.
esp_err_t kct_device_session_get_last_error(const kct_device_session *session, kct_device_session_error *error)
{
    if(session == NULL || error == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }
    *error = session->last_error;

    return ESP_OK;
}

/// @brief Unmount before deinitialising the display and touch controller.
esp_err_t kct_device_session_deinitialize(kct_device_session *session)
{
    if(session == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t result = kct_device_session_unmount_sdcard(session);
    if(result != ESP_OK)
    {
        return result;
    }

    if(session->display_cleanup_needed)
    {
        // Cleanup is needed even when startup failed before display_ready. Retain the flag if a touch device, GPIO or
        // owned bus cannot be released yet; the application can then retry deinitialisation.
        // The combined shutdown can release one peripheral and fail on another. Stop forwarding operations as soon as
        // teardown begins; retain cleanup ownership.
        session->display_ready = false;
        result = kct_touch_display_and_mcu_development_devices_deinitialize(&session->touch_display);
        session->last_error.operation = KCT_DEVICE_SESSION_OPERATION_DISPLAY_STOP;
        session->last_error.result = result;

        if(result == ESP_OK)
        {
            session->display_cleanup_needed = false;
        }
    }

    return result;
}

// End of file.
