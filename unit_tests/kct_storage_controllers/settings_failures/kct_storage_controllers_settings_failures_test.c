///
/// @file kct_storage_controllers_settings_failures_test.c
///
/// @brief Verify NVS errors propagate and handles close on all failure paths.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "kct_storage_controllers_settings.h"

typedef struct
{
    esp_err_t flash_result;
    esp_err_t open_result;
    esp_err_t read_result;
    esp_err_t write_result;
    esp_err_t commit_result;
    unsigned int flash_calls;
    unsigned int open_calls;
    unsigned int read_calls;
    unsigned int write_calls;
    unsigned int commit_calls;
    unsigned int close_calls;
    bool handle_open;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture = {.flash_result = ESP_OK,
        .open_result = ESP_OK,
        .read_result = ESP_ERR_NVS_NOT_FOUND,
        .write_result = ESP_OK,
        .commit_result = ESP_OK};
    return &fixture;
}

/// @brief Reset the fault injection and call accounting for an independent scenario.
static void reset_fixture(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(!mock->handle_open, __FILE__, __LINE__);
    mock->flash_result = ESP_OK;
    mock->open_result = ESP_OK;
    mock->read_result = ESP_ERR_NVS_NOT_FOUND;
    mock->write_result = ESP_OK;
    mock->commit_result = ESP_OK;
    mock->flash_calls = 0u;
    mock->open_calls = 0u;
    mock->read_calls = 0u;
    mock->write_calls = 0u;
    mock->commit_calls = 0u;
    mock->close_calls = 0u;
}

esp_err_t nvs_flash_init(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    mock->flash_calls++;
    return mock->flash_result;
}

esp_err_t nvs_open(const char *namespace_name, nvs_open_mode_t mode, nvs_handle_t *handle)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(strcmp(namespace_name, "test") == 0 && !mock->handle_open, __FILE__, __LINE__);
    kct_unit_test_check(mode == NVS_READONLY || mode == NVS_READWRITE, __FILE__, __LINE__);
    mock->open_calls++;
    if(mock->open_result == ESP_OK)
    {
        *handle = 1u;
        mock->handle_open = true;
    }
    return mock->open_result;
}

esp_err_t nvs_get_blob(nvs_handle_t handle, const char *key, uint8_t *data, size_t *byte_count)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(handle == 1u && mock->handle_open && data != NULL && byte_count != NULL, __FILE__, __LINE__);
    kct_unit_test_check(strcmp(key, mock->read_calls == 0u ? "slot_a" : "slot_b") == 0, __FILE__, __LINE__);
    mock->read_calls++;
    return mock->read_result;
}

esp_err_t nvs_set_blob(nvs_handle_t handle, const char *key, const uint8_t *data, size_t byte_count)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(handle == 1u && mock->handle_open && data != NULL && byte_count > 0u, __FILE__, __LINE__);
    kct_unit_test_check(strcmp(key, "slot_a") == 0, __FILE__, __LINE__);
    mock->write_calls++;
    return mock->write_result;
}

esp_err_t nvs_commit(nvs_handle_t handle)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(handle == 1u && mock->handle_open, __FILE__, __LINE__);
    mock->commit_calls++;
    return mock->commit_result;
}

void nvs_close(nvs_handle_t handle)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(handle == 1u && mock->handle_open, __FILE__, __LINE__);
    mock->handle_open = false;
    mock->close_calls++;
}

/// @brief Each failed save stage must stop further writes and release any acquired handle.
static void test_save_failures(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    const uint8_t settings[] = {1u, 2u};
    reset_fixture();
    mock->flash_result = ESP_ERR_NO_MEM;
    kct_unit_test_check(ESP_ERR_NO_MEM == kct_storage_controllers_settings_save("test", settings, sizeof(settings)),
        __FILE__, __LINE__);
    kct_unit_test_check(
        mock->flash_calls == 1u && mock->open_calls == 0u && mock->close_calls == 0u, __FILE__, __LINE__);
    reset_fixture();
    mock->open_result = ESP_ERR_TIMEOUT;
    kct_unit_test_check(ESP_ERR_TIMEOUT == kct_storage_controllers_settings_save("test", settings, sizeof(settings)),
        __FILE__, __LINE__);
    kct_unit_test_check(
        mock->open_calls == 1u && mock->read_calls == 0u && mock->close_calls == 0u, __FILE__, __LINE__);
    reset_fixture();
    mock->read_result = ESP_FAIL;
    kct_unit_test_check(ESP_FAIL == kct_storage_controllers_settings_save("test", settings, sizeof(settings)), __FILE__,
        __LINE__);
    kct_unit_test_check(
        mock->read_calls == 1u && mock->write_calls == 0u && mock->commit_calls == 0u && mock->close_calls == 1u,
        __FILE__, __LINE__);
    reset_fixture();
    mock->write_result = ESP_ERR_NO_MEM;
    kct_unit_test_check(ESP_ERR_NO_MEM == kct_storage_controllers_settings_save("test", settings, sizeof(settings)),
        __FILE__, __LINE__);
    kct_unit_test_check(
        mock->read_calls == 2u && mock->write_calls == 1u && mock->commit_calls == 0u && mock->close_calls == 1u,
        __FILE__, __LINE__);
    reset_fixture();
    mock->commit_result = ESP_ERR_TIMEOUT;
    kct_unit_test_check(ESP_ERR_TIMEOUT == kct_storage_controllers_settings_save("test", settings, sizeof(settings)),
        __FILE__, __LINE__);
    kct_unit_test_check(
        mock->write_calls == 1u && mock->commit_calls == 1u && mock->close_calls == 1u && !mock->handle_open, __FILE__,
        __LINE__);
}

/// @brief Read failures must clear the reported size without modifying the destination.
static void test_load_failures(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    uint8_t settings = 42u;
    size_t length = 99u;
    reset_fixture();
    mock->open_result = ESP_ERR_NVS_NOT_FOUND;
    kct_unit_test_check(ESP_ERR_NOT_FOUND == kct_storage_controllers_settings_load("test", &settings, 1u, &length),
        __FILE__, __LINE__);
    kct_unit_test_check(length == 0u && settings == 42u && mock->close_calls == 0u, __FILE__, __LINE__);
    reset_fixture();
    length = 99u;
    mock->read_result = ESP_ERR_TIMEOUT;
    kct_unit_test_check(ESP_ERR_TIMEOUT == kct_storage_controllers_settings_load("test", &settings, 1u, &length),
        __FILE__, __LINE__);
    kct_unit_test_check(
        length == 0u && settings == 42u && mock->close_calls == 1u && !mock->handle_open, __FILE__, __LINE__);
    reset_fixture();
    mock->read_result = ESP_ERR_NVS_TYPE_MISMATCH;
    kct_unit_test_check(ESP_ERR_NOT_FOUND == kct_storage_controllers_settings_load("test", &settings, 1u, &length),
        __FILE__, __LINE__);
    kct_unit_test_check(mock->read_calls == 2u && mock->close_calls == 1u, __FILE__, __LINE__);
    reset_fixture();
    kct_unit_test_check(ESP_ERR_INVALID_SIZE ==
            kct_storage_controllers_settings_save("test", &settings, KCT_STORAGE_CONTROLLERS_SETTINGS_MAX_BYTES + 1u),
        __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_ARG == kct_storage_controllers_settings_save("1234567890123456", &settings, 1u),
        __FILE__, __LINE__);
    kct_unit_test_check(mock->flash_calls == 0u, __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_storage_controllers_settings_save("test", NULL, 0u), __FILE__, __LINE__);
    kct_unit_test_check(
        mock->write_calls == 1u && mock->commit_calls == 1u && mock->close_calls == 1u, __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_save_failures();
    test_load_failures();
    return 0;
}

// End of file.
