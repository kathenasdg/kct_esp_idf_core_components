///
/// @file kct_storage_controllers_settings_recovery_test.c
///
/// @brief Verify NVS settings persistence and CRC-protected fallback.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <string.h>

#include "nvs.h"
#include "nvs_flash.h"

#include "kct_unit_test_check.h"
#include "kct_storage_controllers_settings.h"

/// @brief Map the two expected NVS keys to their simulated storage slots.
static unsigned get_slot_index(const char *key)
{
    if(strcmp(key, "slot_a") == 0)
    {
        return 0;
    }
    kct_unit_test_check(strcmp("slot_b", key) == 0, __FILE__, __LINE__);
    return 1;
}

/// @brief Test double for nvs_flash_init().
esp_err_t nvs_flash_init(void)
{
    return ESP_OK;
}

/// @brief Test double for nvs_open().
esp_err_t nvs_open(const char *namespace_name, nvs_open_mode_t mode, nvs_handle_t *handle)
{
    (void)mode;
    kct_unit_test_check(strcmp("test", namespace_name) == 0, __FILE__, __LINE__);
    *handle = 1;
    return ESP_OK;
}

typedef struct
{
    unsigned char slot_data[2][KCT_STORAGE_CONTROLLERS_SETTINGS_MAX_BYTES + 32];
    size_t slot_lengths[2];
    unsigned commit_count;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture;
    return &fixture;
}

/// @brief Test double for nvs_get_blob().
esp_err_t nvs_get_blob(nvs_handle_t handle, const char *key, uint8_t *data, size_t *byte_count)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(1u == handle, __FILE__, __LINE__);
    unsigned slot_index = get_slot_index(key);
    if(!mock->slot_lengths[slot_index])
    {
        return ESP_ERR_NVS_NOT_FOUND;
    }
    if(*byte_count < mock->slot_lengths[slot_index])
    {
        return ESP_ERR_NVS_INVALID_LENGTH;
    }
    *byte_count = mock->slot_lengths[slot_index];
    memcpy(data, mock->slot_data[slot_index], *byte_count);
    return ESP_OK;
}

/// @brief Test double for nvs_set_blob().
esp_err_t nvs_set_blob(nvs_handle_t handle, const char *key, const uint8_t *data, size_t byte_count)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(1u == handle, __FILE__, __LINE__);
    unsigned slot_index = get_slot_index(key);
    kct_unit_test_check(byte_count <= sizeof(mock->slot_data[slot_index]), __FILE__, __LINE__);
    memcpy(mock->slot_data[slot_index], data, byte_count);
    mock->slot_lengths[slot_index] = byte_count;
    return ESP_OK;
}

/// @brief Test double for nvs_commit().
esp_err_t nvs_commit(nvs_handle_t handle)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(1u == handle, __FILE__, __LINE__);
    ++mock->commit_count;
    return ESP_OK;
}

/// @brief Test double for nvs_close().
void nvs_close(nvs_handle_t handle)
{
    kct_unit_test_check(1u == handle, __FILE__, __LINE__);
}

/// @brief Verify NVS settings persistence and CRC-protected fallback.
static void test_settings_recovery(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    uint8_t first_settings[] = {1, 2, 3};
    uint8_t second_settings[] = {4, 5};
    uint8_t loaded_settings[8] = {0};
    size_t byte_count = 99;

    // An empty namespace must report that no settings exist.
    kct_unit_test_check(ESP_ERR_NOT_FOUND ==
            kct_storage_controllers_settings_load("test", loaded_settings, sizeof(loaded_settings), &byte_count),
        __FILE__, __LINE__);
    kct_unit_test_check(0u == byte_count, __FILE__, __LINE__);

    // Save two versions in alternating slots.
    kct_unit_test_check(ESP_OK == kct_storage_controllers_settings_save("test", first_settings, sizeof(first_settings)),
        __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK ==
            kct_storage_controllers_settings_save("test", second_settings, sizeof(second_settings)),
        __FILE__, __LINE__);
    kct_unit_test_check(2u == mock->commit_count, __FILE__, __LINE__);

    // Report the required size without accepting a short destination.
    kct_unit_test_check(ESP_ERR_INVALID_SIZE ==
            kct_storage_controllers_settings_load("test", loaded_settings, 1, &byte_count),
        __FILE__, __LINE__);
    kct_unit_test_check(sizeof(second_settings) == byte_count, __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK ==
            kct_storage_controllers_settings_load("test", loaded_settings, sizeof(loaded_settings), &byte_count),
        __FILE__, __LINE__);
    kct_unit_test_check(sizeof(second_settings) == byte_count, __FILE__, __LINE__);
    kct_unit_test_check(!memcmp(second_settings, loaded_settings, byte_count), __FILE__, __LINE__);

    // Corrupt the newest slot sequence; CRC validation must recover the older slot.
    mock->slot_data[1][0] ^= 1;
    kct_unit_test_check(ESP_OK ==
            kct_storage_controllers_settings_load("test", loaded_settings, sizeof(loaded_settings), &byte_count),
        __FILE__, __LINE__);
    kct_unit_test_check(sizeof(first_settings) == byte_count, __FILE__, __LINE__);
    kct_unit_test_check(!memcmp(first_settings, loaded_settings, byte_count), __FILE__, __LINE__);

    // Reject an empty namespace or a null settings buffer.
    kct_unit_test_check(ESP_ERR_INVALID_ARG ==
            kct_storage_controllers_settings_save("", first_settings, sizeof(first_settings)),
        __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_ARG == kct_storage_controllers_settings_save("test", NULL, 1), __FILE__,
        __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_settings_recovery();
    return 0;
}

// End of file.
