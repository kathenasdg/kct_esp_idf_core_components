///
/// @file kct_touch_controllers_profile_lifecycle_test.c
///
/// @brief Verify owned and borrowed I2C profile setup and cleanup. Project developer: Philip Wyett
/// <development.group@kathenas.org>, All rights reserved. License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_device_configuration.h"
#include "kct_touch_controllers.h"
#include "kct_io_expanders_tca9554.h"

esp_err_t kct_touch_controllers_get_build_configuration(kct_touch_controllers_build_configuration *config)
{
    *config = (kct_touch_controllers_build_configuration)
    {
        .controller = KCT_TOUCH_CONTROLLERS_CONTROLLER_FT6336U,
        .reset_gpio_number = GPIO_NUM_NC, .i2c_data_gpio_number = 10,
        .i2c_clock_gpio_number = 11, .i2c_address = 0x38, .i2c_port = I2C_NUM_1
    };
    return ESP_OK;
}

typedef struct
{
    struct kct_mock_i2c_bus bus;
    struct kct_mock_i2c_device device;
    unsigned bus_created, bus_deleted, device_removed;
    esp_err_t probe_result, delete_result;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture;
    return &fixture;
}

esp_err_t i2c_new_master_bus(const i2c_master_bus_config_t *config, i2c_master_bus_handle_t *handle)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(config->i2c_port == I2C_NUM_1 && config->sda_io_num == 10 && config->scl_io_num == 11 &&
        config->flags.enable_internal_pullup, __FILE__, __LINE__);
    ++mock->bus_created;
    *handle = &mock->bus;
    return ESP_OK;
}

esp_err_t i2c_del_master_bus(i2c_master_bus_handle_t handle)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(handle == &mock->bus, __FILE__, __LINE__);
    ++mock->bus_deleted;
    return mock->delete_result;
}

esp_err_t kct_touch_controllers_probe_from_build_profile(i2c_master_bus_handle_t handle, uint8_t *address)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(handle == &mock->bus, __FILE__, __LINE__);
    *address = 0x38;
    return mock->probe_result;
}

esp_err_t kct_touch_controllers_add_i2c_device_from_build_profile(i2c_master_bus_handle_t handle,
    i2c_master_dev_handle_t *output)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(handle == &mock->bus, __FILE__, __LINE__);
    *output = &mock->device;
    return ESP_OK;
}

esp_err_t kct_touch_controllers_initialize_from_build_profile(kct_touch_controllers_device *touch,
    i2c_master_dev_handle_t handle)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(handle == &mock->device, __FILE__, __LINE__);
    touch->initialized = true;
    return ESP_OK;
}

esp_err_t kct_touch_controllers_deinitialize(kct_touch_controllers_device *touch)
{
    touch->initialized = false;
    return ESP_OK;
}

esp_err_t kct_touch_controllers_remove_i2c_device(i2c_master_dev_handle_t *handle)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(*handle == &mock->device, __FILE__, __LINE__);
    ++mock->device_removed;
    *handle = NULL;
    return ESP_OK;
}

// Unused controller and expander operations are linked but must not be invoked in this test.
esp_err_t kct_touch_controllers_gt911_prepare(gpio_num_t reset, gpio_num_t interrupt, uint8_t address)
{
    (void)reset;
    (void)interrupt;
    (void)address;
    return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t kct_touch_controllers_ft6336u_prepare(gpio_num_t reset)
{
    (void)reset;
    return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t kct_touch_controllers_cst816s_prepare(gpio_num_t reset)
{
    (void)reset;
    return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t kct_touch_controllers_cst9220_prepare(gpio_num_t reset)
{
    (void)reset;
    return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t kct_io_expanders_tca9554_prepare_waveshare_gt911(kct_io_expanders_tca9554 *expander)
{
    (void)expander;
    return ESP_ERR_NOT_SUPPORTED;
}

const kct_device_configuration_profile *kct_device_configuration_get_display_with_mcu_devices_build_profile(void)
{
    return NULL;
}

esp_err_t kct_touch_controllers_read_points(kct_touch_controllers_device *touch, kct_touch_controllers_point *points,
    size_t capacity, size_t *count)
{
    (void)touch;
    (void)points;
    (void)capacity;
    (void)count;
    return ESP_ERR_NOT_SUPPORTED;
}

int main(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_touch_controllers_profile_device profile = {0};
    kct_unit_test_check(
        kct_touch_controllers_profile_initialize_with_bus(&profile, NULL) == ESP_ERR_INVALID_ARG, __FILE__, __LINE__);
    kct_unit_test_check(kct_touch_controllers_profile_initialize(&profile) == ESP_OK && profile.bus_owned &&
        profile.touch_device.initialized && mock->bus_created == 1u, __FILE__, __LINE__);
    kct_unit_test_check(
        kct_touch_controllers_profile_initialize(&profile) == ESP_ERR_INVALID_STATE, __FILE__, __LINE__);
    kct_unit_test_check(kct_touch_controllers_profile_deinitialize(&profile) == ESP_OK && mock->bus_deleted == 1u &&
            mock->device_removed == 1u && profile.bus_handle == NULL,
        __FILE__, __LINE__);
    kct_unit_test_check(kct_touch_controllers_profile_initialize_with_bus(&profile, &mock->bus) == ESP_OK &&
            !profile.bus_owned && mock->bus_created == 1u,
        __FILE__, __LINE__);
    kct_unit_test_check(kct_touch_controllers_profile_deinitialize(&profile) == ESP_OK && mock->bus_deleted == 1u &&
            mock->device_removed == 2u && profile.bus_handle == NULL,
        __FILE__, __LINE__);
    mock->probe_result = ESP_ERR_NOT_FOUND;
    mock->delete_result = ESP_FAIL;
    kct_unit_test_check(kct_touch_controllers_profile_initialize(&profile) == ESP_ERR_NOT_FOUND && profile.bus_owned &&
        profile.bus_handle == &mock->bus && mock->bus_deleted == 2u, __FILE__, __LINE__);
    mock->delete_result = ESP_OK;
    kct_unit_test_check(kct_touch_controllers_profile_deinitialize(&profile) == ESP_OK && mock->bus_deleted == 3u &&
        profile.bus_handle == NULL, __FILE__, __LINE__);
    kct_unit_test_check(kct_touch_controllers_profile_initialize_with_bus(&profile, &mock->bus) == ESP_ERR_NOT_FOUND &&
        !profile.bus_owned && profile.bus_handle == NULL && mock->bus_deleted == 3u, __FILE__, __LINE__);
    return EXIT_SUCCESS;
}

// End of file.
