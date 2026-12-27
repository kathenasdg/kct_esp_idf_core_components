///
/// @file kct_storage_controllers_usb_unavailable_test.c
///
/// @brief Verify unsupported USB builds report a safe stopped state.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_storage_controllers_usb.h"

/// @brief Unsupported builds must reject operations without exposing a mount point.
static void test_usb_unavailable(void)
{
    kct_storage_controllers_usb storage = {0};
    kct_storage_controllers_usb_configuration configuration = {0};
    char contents[] = "unchanged";
    kct_unit_test_check(ESP_ERR_INVALID_ARG == kct_storage_controllers_usb_get_default_configuration(NULL), __FILE__,
        __LINE__);
    kct_unit_test_check(ESP_ERR_NOT_SUPPORTED == kct_storage_controllers_usb_get_default_configuration(&configuration),
        __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_NOT_SUPPORTED == kct_storage_controllers_usb_initialize(&storage), __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_ARG ==
            kct_storage_controllers_usb_initialize_with_configuration(&storage, NULL),
        __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_NOT_SUPPORTED ==
            kct_storage_controllers_usb_initialize_with_configuration(&storage, &configuration),
        __FILE__, __LINE__);
    kct_unit_test_check(KCT_STORAGE_CONTROLLERS_USB_STOPPED == kct_storage_controllers_usb_get_status(&storage),
        __FILE__, __LINE__);
    kct_unit_test_check(KCT_STORAGE_CONTROLLERS_USB_LIFECYCLE_STOPPED ==
            kct_storage_controllers_usb_get_lifecycle(&storage),
        __FILE__, __LINE__);
    kct_unit_test_check(NULL == kct_storage_controllers_usb_get_mount_point(&storage), __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_NOT_SUPPORTED == kct_storage_controllers_usb_get_last_error(&storage), __FILE__,
        __LINE__);
    kct_unit_test_check(ESP_ERR_NOT_SUPPORTED == kct_storage_controllers_usb_get_cleanup_error(&storage), __FILE__,
        __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_ARG ==
            kct_storage_controllers_usb_read_text(&storage, "test.txt", contents, 0u),
        __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_NOT_SUPPORTED ==
            kct_storage_controllers_usb_read_text(&storage, "test.txt", contents, sizeof(contents)),
        __FILE__, __LINE__);
    kct_unit_test_check(strcmp(contents, "unchanged") == 0, __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_NOT_SUPPORTED == kct_storage_controllers_usb_write_text(&storage, "test.txt", contents),
        __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_NOT_SUPPORTED == kct_storage_controllers_usb_deinitialize(&storage), __FILE__,
        __LINE__);
    kct_unit_test_check(!storage.initialized && !storage.mounted, __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_usb_unavailable();
    return 0;
}

// End of file.
