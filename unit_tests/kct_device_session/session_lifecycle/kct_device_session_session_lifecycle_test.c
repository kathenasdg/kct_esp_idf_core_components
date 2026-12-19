///
/// @file kct_device_session_session_lifecycle_test.c
///
/// @brief Verify device session lifetime and partial-failure recovery.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_device_session.h"
#include "kct_device_configuration.h"

static bool storage_failure;
static bool display_failure;
static bool display_stop_failure;
static bool storage_stop_failure;
static unsigned fill_count;
static unsigned unmount_count;
static unsigned display_stop_count;

/// @brief Test double for kct_device_configuration_get_profiles().
const kct_device_configuration_active_profiles *kct_device_configuration_get_profiles(void)
{
    return NULL;
}

/// @brief Test double for kct_device_configuration_check_active_peripherals().
kct_device_configuration_validation_status kct_device_configuration_check_active_peripherals(
    const kct_device_configuration_active_profiles *profiles, bool sdcard_enabled,
    bool usb_enabled, bool audio_enabled, kct_device_configuration_pin_conflict *conflict)
{
    (void)profiles;
    (void)sdcard_enabled;
    (void)usb_enabled;
    (void)audio_enabled;
    (void)conflict;
    return KCT_DEVICE_CONFIGURATION_VALID;
}

/// @brief Test double for kct_touch_display_and_mcu_development_devices_initialize_from_build_profile().
esp_err_t kct_touch_display_and_mcu_development_devices_initialize_from_build_profile(
    kct_touch_display_and_mcu_development_devices *display)
{
    display->initialized = !display_failure;
    display->display_initialization_attempted = true;
    return display_failure ? ESP_FAIL : ESP_OK;
}

/// @brief Test double for kct_touch_display_and_mcu_development_devices_deinitialize().
esp_err_t kct_touch_display_and_mcu_development_devices_deinitialize(
    kct_touch_display_and_mcu_development_devices *display)
{
    ++display_stop_count;
    display->initialized = false;
    display->display_initialization_attempted = display_stop_failure;
    return display_stop_failure ? ESP_FAIL : ESP_OK;
}

/// @brief Test double for kct_storage_controllers_initialize_from_build_profile().
esp_err_t kct_storage_controllers_initialize_from_build_profile(kct_storage_controllers *storage)
{
    storage->sdcard.mounted = !storage_failure;
    return storage_failure ? ESP_ERR_TIMEOUT : ESP_OK;
}

/// @brief Test double for kct_storage_controllers_deinitialize().
esp_err_t kct_storage_controllers_deinitialize(kct_storage_controllers *storage)
{
    ++unmount_count;
    storage->sdcard.mounted = false;
    storage->sdcard.bus_owned = storage_stop_failure;
    return storage_stop_failure ? ESP_FAIL : ESP_OK;
}

/// @brief Test double for kct_touch_display_and_mcu_development_devices_read_touch_points().
esp_err_t kct_touch_display_and_mcu_development_devices_read_touch_points(
    kct_touch_display_and_mcu_development_devices *display, kct_touch_controllers_point *points,
    size_t capacity, size_t *point_count)
{
    (void)display;
    (void)points;
    (void)capacity;
    *point_count = 0;
    return ESP_OK;
}

/// @brief Test double for kct_touch_display_and_mcu_development_devices_get_dimensions().
esp_err_t kct_touch_display_and_mcu_development_devices_get_dimensions(
    const kct_touch_display_and_mcu_development_devices *display, uint16_t *width, uint16_t *height)
{
    kct_unit_test_check(display->initialized, __FILE__, __LINE__);
    *width = 320;
    *height = 240;
    return ESP_OK;
}

/// @brief Test double for kct_touch_display_and_mcu_development_devices_fill_rectangle().
esp_err_t kct_touch_display_and_mcu_development_devices_fill_rectangle(
    kct_touch_display_and_mcu_development_devices *display, uint16_t start_x, uint16_t start_y,
    uint16_t end_x, uint16_t end_y, uint16_t colour)
{
    kct_unit_test_check(display->initialized, __FILE__, __LINE__);
    kct_unit_test_check(0 == start_x, __FILE__, __LINE__);
    kct_unit_test_check(0 == start_y, __FILE__, __LINE__);
    kct_unit_test_check(319 == end_x, __FILE__, __LINE__);
    kct_unit_test_check(239 == end_y, __FILE__, __LINE__);
    kct_unit_test_check(0x1234 == colour, __FILE__, __LINE__);
    ++fill_count;
    return ESP_OK;
}

/// @brief Verify device session lifetime and partial-failure recovery.
static void test_session_lifecycle(void)
{
    kct_device_session session = {0};
    kct_device_session_error error;
    kct_unit_test_check(ESP_ERR_INVALID_STATE == kct_device_session_set_background(&session, 0x1234),
        __FILE__, __LINE__);

    // A missing SD card must not prevent the display from starting.
    storage_failure = true;
    kct_unit_test_check(ESP_OK == kct_device_session_initialize_from_build_profile(&session, true), __FILE__, __LINE__);
    kct_unit_test_check(session.display_ready, __FILE__, __LINE__);
    kct_unit_test_check(!kct_device_session_storage_is_ready(&session), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_device_session_get_last_error(&session, &error),
        __FILE__, __LINE__);
    kct_unit_test_check(KCT_DEVICE_SESSION_OPERATION_STORAGE_MOUNT == error.operation,
        __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_TIMEOUT == error.result, __FILE__, __LINE__);

    // Verify the complete display bounds are passed to the fill operation.
    kct_unit_test_check(ESP_OK == kct_device_session_set_background(&session, 0x1234),
        __FILE__, __LINE__);
    kct_unit_test_check(1u == fill_count, __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_STATE == kct_device_session_initialize_from_build_profile(&session, true),
        __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_device_session_deinitialize(&session), __FILE__, __LINE__);
    kct_unit_test_check(0u == unmount_count, __FILE__, __LINE__);
    kct_unit_test_check(1u == display_stop_count, __FILE__, __LINE__);

    // Retry with storage available and verify both resources are released.
    storage_failure = false;
    kct_unit_test_check(ESP_OK == kct_device_session_initialize_from_build_profile(&session, true), __FILE__, __LINE__);
    kct_unit_test_check(kct_device_session_storage_is_ready(&session), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_device_session_deinitialize(&session), __FILE__, __LINE__);
    kct_unit_test_check(1u == unmount_count, __FILE__, __LINE__);
    kct_unit_test_check(2u == display_stop_count, __FILE__, __LINE__);

    // Retain the cleanup requirement after a failed display start.
    display_failure = true;
    kct_unit_test_check(ESP_FAIL == kct_device_session_initialize_from_build_profile(&session, false), __FILE__, __LINE__);
    kct_unit_test_check(session.display_cleanup_needed, __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_device_session_deinitialize(&session), __FILE__, __LINE__);
    kct_unit_test_check(3u == display_stop_count, __FILE__, __LINE__);

    // A partial shutdown cannot advertise an unmounted card or a torn-down display.
    display_failure = false;
    kct_unit_test_check(ESP_OK == kct_device_session_initialize_from_build_profile(&session, true), __FILE__, __LINE__);
    storage_stop_failure = true;
    kct_unit_test_check(ESP_FAIL == kct_device_session_deinitialize(&session), __FILE__, __LINE__);
    kct_unit_test_check(!session.storage_ready && session.storage_cleanup_needed &&
        session.display_ready, __FILE__, __LINE__);
    storage_stop_failure = false;
    display_stop_failure = true;
    kct_unit_test_check(ESP_FAIL == kct_device_session_deinitialize(&session), __FILE__, __LINE__);
    kct_unit_test_check(!session.display_ready && session.display_cleanup_needed &&
        !session.storage_cleanup_needed, __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_STATE == kct_device_session_set_background(&session, 0x1234),
        __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_STATE == kct_device_session_initialize_from_build_profile(&session, true),
        __FILE__, __LINE__);
    display_stop_failure = false;
    kct_unit_test_check(ESP_OK == kct_device_session_deinitialize(&session), __FILE__, __LINE__);
    kct_unit_test_check(!session.display_cleanup_needed, __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_session_lifecycle();
    return 0;
}

// End of file.
