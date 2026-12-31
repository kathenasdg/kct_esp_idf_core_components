///
/// @file kct_device_session.h
///
/// @brief One-call YAML device startup and optional SD-card support.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "kct_touch_display_and_mcu_development_devices.h"
#include "kct_storage_controllers.h"

/// @brief Identify which stage last reported a meaningful result.
/// @details Use an enum instead of allocating an error-message string.
typedef enum
{
    KCT_DEVICE_SESSION_OPERATION_NONE = 0,
    KCT_DEVICE_SESSION_OPERATION_DISPLAY_START,
    KCT_DEVICE_SESSION_OPERATION_STORAGE_MOUNT,
    KCT_DEVICE_SESSION_OPERATION_STORAGE_UNMOUNT,
    KCT_DEVICE_SESSION_OPERATION_DISPLAY_STOP
} kct_device_session_operation;

/// @brief Small error report suitable for logging or a user interface.
/// @details A failing ESP-IDF result is never replaced by a generic flag.
typedef struct
{
    kct_device_session_operation operation; ///< Stage producing the result.
    esp_err_t result; ///< Original error from the underlying component.
} kct_device_session_error;

/// @brief Caller-owned session without extra worker tasks or heap objects.
/// @details The display and touch components own their initialised hardware and the optional SD-card backend owns or
/// borrows its SPI host. There is no additional configuration to fill out when the device profile is selected.
/// Zero-initialise this structure and keep it alive for the application's lifetime; close every manually opened file
/// stream before deinitialising. Resource ownership is also retained after a failed display startup or cleanup so
/// deinitialisation may safely be retried.
typedef struct
{
    kct_touch_display_and_mcu_development_devices touch_display; ///< Touch and display.
    kct_storage_controllers storage; ///< Optional SD-card interface.
    esp_err_t storage_result; ///< Last SD-card mount attempt.
    kct_device_session_error last_error; ///< Last recorded stage and result.
    bool display_ready; ///< The combined controller is initialised.
    bool display_cleanup_needed; ///< Display still owns hardware resources.
    bool storage_ready; ///< The SD card is mounted.
    bool storage_cleanup_needed; ///< Storage still owns a resource.
} kct_device_session;

/// @brief Start the YAML-selected display and touch with one API call.
/// @details The function performs profile translation, touch-bus setup and display startup. When mount_sdcard is true,
/// it also tries mounting the YAML-configured card. A missing SD card is not a display startup failure: a successful
/// return means display and touch are usable. Inspect storage_result or kct_device_session_storage_is_ready() for
/// SD-card access. No background task or extra persistent transfer buffer is introduced.
/// @param session Zero-initialised, caller-owned session.
/// @param mount_sdcard True to mount the card selected by the board YAML.
esp_err_t kct_device_session_initialize_from_build_profile(kct_device_session *session, bool mount_sdcard);

/// @brief Start display and touch using the selected build profile. Storage stays offline.
/// @note Zero-initialise the session, keep its address stable and deinitialise it even if startup fails.
static inline esp_err_t kct_device_session_initialize(kct_device_session *session)
{
    return kct_device_session_initialize_from_build_profile(session, false);
}

/// @brief Mount the profile-selected SD card while display and touch remain active.
/// @details Returns the actual mount result. Mounting an already mounted card succeeds without probing the media.
/// If an earlier attempt left an owned bus, call kct_device_session_unmount_sdcard() before retrying.
/// @note Serialise all session operations. Check other optional peripherals separately if sharing pins.
esp_err_t kct_device_session_mount_sdcard(kct_device_session *session);

/// @brief Release only the card and its owned bus. Safe to repeat when no storage is active.
/// @note Close all streams first. Retry on failure before removing the card or discarding the session.
esp_err_t kct_device_session_unmount_sdcard(kct_device_session *session);

/// @brief Read up to capacity touch points through the configured controller.
esp_err_t kct_device_session_read_touch_points(kct_device_session *session, kct_touch_controllers_point *points,
    size_t capacity, size_t *count);

/// @brief Fill the selected display without needing its dimensions.
esp_err_t kct_device_session_set_background(kct_device_session *session, uint16_t rgb565_colour);

/// @brief Report whether the optional card has mounted successfully.
bool kct_device_session_storage_is_ready(const kct_device_session *session);

/// @brief Read the last meaningful result, including its original error.
/// @details A combined startup can succeed even when mounting fails. This report preserves the storage
/// failure for diagnostics.
/// @param session Caller-owned device session.
/// @param error Caller-owned output; no heap allocation is performed.
esp_err_t kct_device_session_get_last_error(const kct_device_session *session, kct_device_session_error *error);

/// @brief Release owned hardware in the reverse order of startup.
/// @details The SD card is unmounted before shutting down touch and display. If unmounting fails, or a file stream is
/// still open, the session remains active to allow a retry. The caller never needs to delete the touch bus created by
/// the high-level initialiser separately.
esp_err_t kct_device_session_deinitialize(kct_device_session *session);

// End of file.
