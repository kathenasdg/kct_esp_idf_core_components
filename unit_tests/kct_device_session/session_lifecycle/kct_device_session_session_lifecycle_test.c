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

/// @brief Test double for kct_device_configuration_get_profiles().
kct_device_configuration_active_profiles kct_device_configuration_get_profiles(void)
{
    return (kct_device_configuration_active_profiles){0};
}

typedef struct
{
    bool pin_conflict;
    unsigned mount_count;
    bool storage_failure;
    bool display_failure;
    bool display_stop_failure;
    bool storage_stop_failure;
    unsigned fill_count;
    unsigned unmount_count;
    unsigned display_stop_count;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture;
    return &fixture;
}

/// @brief Test double for kct_device_configuration_check_peripheral_pins().
kct_device_configuration_validation_status kct_device_configuration_check_peripheral_pins(
    const kct_device_configuration_active_profiles *profiles, kct_device_configuration_peripherals peripherals,
    kct_device_configuration_pin_conflict *conflict)
{
    (void)profiles;
    (void)conflict;
    return peripherals.sdcard && kct_get_fixture()->pin_conflict ?
        KCT_DEVICE_CONFIGURATION_CONFLICTING_GPIO : KCT_DEVICE_CONFIGURATION_VALID;
}

/// @brief Test double for kct_touch_display_and_mcu_development_devices_initialize_from_build_profile().
esp_err_t kct_touch_display_and_mcu_development_devices_initialize_from_build_profile(
    kct_touch_display_and_mcu_development_devices *display)
{
    kct_test_fixture *mock = kct_get_fixture();
    display->initialized = !mock->display_failure;
    display->display_initialization_attempted = true;
    return mock->display_failure ? ESP_FAIL : ESP_OK;
}

/// @brief Test double for kct_touch_display_and_mcu_development_devices_deinitialize().
esp_err_t kct_touch_display_and_mcu_development_devices_deinitialize(
    kct_touch_display_and_mcu_development_devices *display)
{
    kct_test_fixture *mock = kct_get_fixture();
    ++mock->display_stop_count;
    display->initialized = false;
    display->display_initialization_attempted = mock->display_stop_failure;
    return mock->display_stop_failure ? ESP_FAIL : ESP_OK;
}

/// @brief Test double for kct_storage_controllers_initialize_from_build_profile().
esp_err_t kct_storage_controllers_initialize_from_build_profile(kct_storage_controllers *storage)
{
    kct_test_fixture *mock = kct_get_fixture();
    mock->mount_count++;
    storage->sdcard.mounted = !mock->storage_failure;
    storage->sdcard.bus_owned = mock->storage_stop_failure;
    return mock->storage_failure ? ESP_ERR_TIMEOUT : ESP_OK;
}

/// @brief Test double for kct_storage_controllers_deinitialize().
esp_err_t kct_storage_controllers_deinitialize(kct_storage_controllers *storage)
{
    kct_test_fixture *mock = kct_get_fixture();
    ++mock->unmount_count;
    storage->sdcard.mounted = false;
    storage->sdcard.bus_owned = mock->storage_stop_failure;
    return mock->storage_stop_failure ? ESP_FAIL : ESP_OK;
}

/// @brief Test double for kct_touch_display_and_mcu_development_devices_read_touch_points().
esp_err_t kct_touch_display_and_mcu_development_devices_read_touch_points(
    kct_touch_display_and_mcu_development_devices *display, kct_touch_controllers_point *points, size_t capacity,
    size_t *point_count)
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
    kct_touch_display_and_mcu_development_devices *display, uint16_t start_x, uint16_t start_y, uint16_t end_x,
    uint16_t end_y, uint16_t colour)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(display->initialized, __FILE__, __LINE__);
    kct_unit_test_check(0 == start_x, __FILE__, __LINE__);
    kct_unit_test_check(0 == start_y, __FILE__, __LINE__);
    kct_unit_test_check(319 == end_x, __FILE__, __LINE__);
    kct_unit_test_check(239 == end_y, __FILE__, __LINE__);
    kct_unit_test_check(0x1234 == colour, __FILE__, __LINE__);
    ++mock->fill_count;
    return ESP_OK;
}

/// @brief Verify device session lifetime and partial-failure recovery.
static void test_session_lifecycle(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_device_session session = {0};
    kct_device_session_error error;
    kct_unit_test_check(ESP_ERR_INVALID_STATE == kct_device_session_set_background(&session, 0x1234), __FILE__,
        __LINE__);

    // A missing SD card must not prevent the display from starting.
    mock->storage_failure = true;
    kct_unit_test_check(ESP_OK == kct_device_session_initialize_from_build_profile(&session, true), __FILE__, __LINE__);
    kct_unit_test_check(session.display_ready, __FILE__, __LINE__);
    kct_unit_test_check(!kct_device_session_storage_is_ready(&session), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_device_session_get_last_error(&session, &error), __FILE__, __LINE__);
    kct_unit_test_check(KCT_DEVICE_SESSION_OPERATION_STORAGE_MOUNT == error.operation, __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_TIMEOUT == error.result, __FILE__, __LINE__);

    // Verify the complete display bounds are passed to the fill operation.
    kct_unit_test_check(ESP_OK == kct_device_session_set_background(&session, 0x1234), __FILE__, __LINE__);
    kct_unit_test_check(1u == mock->fill_count, __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_STATE == kct_device_session_initialize_from_build_profile(&session, true),
        __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_device_session_deinitialize(&session), __FILE__, __LINE__);
    kct_unit_test_check(0u == mock->unmount_count, __FILE__, __LINE__);
    kct_unit_test_check(1u == mock->display_stop_count, __FILE__, __LINE__);

    // Retry with storage available and verify both resources are released.
    mock->storage_failure = false;
    kct_unit_test_check(ESP_OK == kct_device_session_initialize_from_build_profile(&session, true), __FILE__, __LINE__);
    kct_unit_test_check(kct_device_session_storage_is_ready(&session), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_device_session_deinitialize(&session), __FILE__, __LINE__);
    kct_unit_test_check(1u == mock->unmount_count, __FILE__, __LINE__);
    kct_unit_test_check(2u == mock->display_stop_count, __FILE__, __LINE__);

    // Retain the cleanup requirement after a failed display start.
    mock->display_failure = true;
    kct_unit_test_check(ESP_FAIL == kct_device_session_initialize_from_build_profile(&session, false), __FILE__,
        __LINE__);
    kct_unit_test_check(session.display_cleanup_needed, __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_device_session_deinitialize(&session), __FILE__, __LINE__);
    kct_unit_test_check(3u == mock->display_stop_count, __FILE__, __LINE__);

    // A partial shutdown cannot advertise an unmounted card or a torn-down display.
    mock->display_failure = false;
    kct_unit_test_check(ESP_OK == kct_device_session_initialize_from_build_profile(&session, true), __FILE__, __LINE__);
    mock->storage_stop_failure = true;
    kct_unit_test_check(ESP_FAIL == kct_device_session_deinitialize(&session), __FILE__, __LINE__);
    kct_unit_test_check(!session.storage_ready && session.storage_cleanup_needed && session.display_ready, __FILE__,
        __LINE__);
    mock->storage_stop_failure = false;
    mock->display_stop_failure = true;
    kct_unit_test_check(ESP_FAIL == kct_device_session_deinitialize(&session), __FILE__, __LINE__);
    kct_unit_test_check(!session.display_ready && session.display_cleanup_needed && !session.storage_cleanup_needed,
        __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_STATE == kct_device_session_set_background(&session, 0x1234), __FILE__,
        __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_STATE == kct_device_session_initialize_from_build_profile(&session, true),
        __FILE__, __LINE__);
    mock->display_stop_failure = false;
    kct_unit_test_check(ESP_OK == kct_device_session_deinitialize(&session), __FILE__, __LINE__);
    kct_unit_test_check(!session.display_cleanup_needed, __FILE__, __LINE__);
}

/// @brief Retry a failed mount without stopping the display or losing ownership of the SPI bus.
static void test_independent_storage(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    *mock = (kct_test_fixture){0};
    kct_device_session session = {0};
    kct_unit_test_check(kct_device_session_mount_sdcard(NULL) == ESP_ERR_INVALID_ARG, __FILE__, __LINE__);
    kct_unit_test_check(kct_device_session_unmount_sdcard(NULL) == ESP_ERR_INVALID_ARG, __FILE__, __LINE__);
    kct_unit_test_check(kct_device_session_mount_sdcard(&session) == ESP_ERR_INVALID_STATE, __FILE__, __LINE__);
    mock->pin_conflict = true;
    kct_unit_test_check(kct_device_session_initialize(&session) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_device_session_mount_sdcard(&session) == ESP_ERR_INVALID_ARG, __FILE__, __LINE__);
    kct_unit_test_check(mock->mount_count == 0u, __FILE__, __LINE__);

    mock->pin_conflict = false;
    mock->storage_failure = true;
    mock->storage_stop_failure = true;
    kct_unit_test_check(kct_device_session_mount_sdcard(&session) == ESP_ERR_TIMEOUT, __FILE__, __LINE__);
    kct_unit_test_check(kct_device_session_mount_sdcard(&session) == ESP_ERR_INVALID_STATE, __FILE__, __LINE__);
    kct_unit_test_check(kct_device_session_unmount_sdcard(&session) == ESP_FAIL, __FILE__, __LINE__);
    mock->storage_stop_failure = false;
    kct_unit_test_check(kct_device_session_unmount_sdcard(&session) == ESP_OK, __FILE__, __LINE__);
    mock->storage_failure = false;
    kct_unit_test_check(kct_device_session_mount_sdcard(&session) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_device_session_mount_sdcard(&session) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_device_session_storage_is_ready(&session) && mock->mount_count == 2u, __FILE__, __LINE__);
    kct_unit_test_check(kct_device_session_unmount_sdcard(&session) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_device_session_unmount_sdcard(&session) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(mock->unmount_count == 3u && mock->display_stop_count == 0u, __FILE__, __LINE__);
    kct_unit_test_check(kct_device_session_set_background(&session, 0x1234) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_device_session_deinitialize(&session) == ESP_OK, __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_session_lifecycle();
    test_independent_storage();
    return 0;
}

// End of file.
