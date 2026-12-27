///
/// @file kct_io_expanders_tca9554_registers_test.c
///
/// @brief Verify TCA9554 register operations, locking and error recovery.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_io_expanders_tca9554.h"
#include "freertos/task.h"

typedef struct
{
    uint8_t registers[4];
    struct kct_mock_i2c_bus bus_token;
    struct kct_mock_i2c_device device_token;
    struct kct_mock_semaphore mutex_token;
    bool mutex_locked;
    bool read_failure;
    unsigned write_count;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture;
    return &fixture;
}

/// @brief Test double for xSemaphoreCreateRecursiveMutex().
SemaphoreHandle_t xSemaphoreCreateRecursiveMutex(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    return &mock->mutex_token;
}

/// @brief Test double for xSemaphoreTakeRecursive().
int xSemaphoreTakeRecursive(SemaphoreHandle_t mutex, TickType_t timeout)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(mutex == &mock->mutex_token, __FILE__, __LINE__);
    kct_unit_test_check(portMAX_DELAY == timeout, __FILE__, __LINE__);
    kct_unit_test_check(!mock->mutex_locked, __FILE__, __LINE__);
    mock->mutex_locked = true;
    return pdTRUE;
}

/// @brief Test double for xSemaphoreGiveRecursive().
int xSemaphoreGiveRecursive(SemaphoreHandle_t mutex)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(mutex == &mock->mutex_token && mock->mutex_locked, __FILE__, __LINE__);
    mock->mutex_locked = false;
    return pdTRUE;
}

/// @brief Test double for vSemaphoreDelete().
void vSemaphoreDelete(SemaphoreHandle_t mutex)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(mutex == &mock->mutex_token && !mock->mutex_locked, __FILE__, __LINE__);
}

/// @brief Test double for vTaskDelay().
void vTaskDelay(TickType_t timeout)
{
    (void)timeout;
}

/// @brief Test double for i2c_master_bus_add_device().
esp_err_t i2c_master_bus_add_device(i2c_master_bus_handle_t bus, const i2c_device_config_t *configuration,
    i2c_master_dev_handle_t *device)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(bus != NULL, __FILE__, __LINE__);
    kct_unit_test_check(0x20 == configuration->device_address, __FILE__, __LINE__);
    kct_unit_test_check(100000u == configuration->scl_speed_hz, __FILE__, __LINE__);
    *device = &mock->device_token;
    return ESP_OK;
}

/// @brief Test double for i2c_master_bus_rm_device().
esp_err_t i2c_master_bus_rm_device(i2c_master_dev_handle_t device)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(device == &mock->device_token, __FILE__, __LINE__);
    return ESP_OK;
}

/// @brief Test double for i2c_master_transmit_receive().
esp_err_t i2c_master_transmit_receive(i2c_master_dev_handle_t device, const uint8_t *address, size_t byte_count,
    uint8_t *value, size_t count, int timeout)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(device == &mock->device_token && mock->mutex_locked, __FILE__, __LINE__);
    kct_unit_test_check(1u == byte_count, __FILE__, __LINE__);
    kct_unit_test_check(1u == count, __FILE__, __LINE__);
    kct_unit_test_check(1000 == timeout, __FILE__, __LINE__);
    kct_unit_test_check(*address < 4, __FILE__, __LINE__);
    if(mock->read_failure)
    {
        return ESP_ERR_TIMEOUT;
    }
    *value = mock->registers[*address];
    return ESP_OK;
}

/// @brief Test double for i2c_master_transmit().
esp_err_t i2c_master_transmit(i2c_master_dev_handle_t device, const uint8_t *address, size_t byte_count, int timeout)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(device == &mock->device_token && mock->mutex_locked, __FILE__, __LINE__);
    kct_unit_test_check(2u == byte_count, __FILE__, __LINE__);
    kct_unit_test_check(1000 == timeout, __FILE__, __LINE__);
    kct_unit_test_check(address[0] < 4, __FILE__, __LINE__);
    mock->registers[address[0]] = address[1];
    ++mock->write_count;
    return ESP_OK;
}

/// @brief Verify TCA9554 register operations, locking and error recovery.
static void test_register_operations(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_io_expanders_tca9554 expander = {0};

    // Initialise the simulated configuration and output registers.
    mock->registers[3] = 0xff;
    mock->registers[1] = 0x80;
    kct_unit_test_check(ESP_ERR_INVALID_ARG == kct_io_expanders_tca9554_set_level(&expander, 0, true), __FILE__,
        __LINE__);
    kct_unit_test_check(
        ESP_OK == kct_io_expanders_tca9554_initialize(&expander, &mock->bus_token, 0x20), __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_STATE == kct_io_expanders_tca9554_initialize(&expander, &mock->bus_token, 0x20),
        __FILE__, __LINE__);

    // Change a single pin without disturbing neighbouring register bits.
    kct_unit_test_check(ESP_OK == kct_io_expanders_tca9554_set_output(&expander, 2), __FILE__, __LINE__);
    kct_unit_test_check(0xfb == mock->registers[3], __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_io_expanders_tca9554_set_level(&expander, 2, true), __FILE__, __LINE__);
    kct_unit_test_check(0x84 == mock->registers[1], __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_io_expanders_tca9554_set_input(&expander, 2), __FILE__, __LINE__);
    kct_unit_test_check(0xff == mock->registers[3], __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_ARG == kct_io_expanders_tca9554_set_level(&expander, 8, true), __FILE__,
        __LINE__);

    // A failed read must not write a register or leave the mutex locked.
    mock->read_failure = true;
    kct_unit_test_check(ESP_ERR_TIMEOUT == kct_io_expanders_tca9554_set_level(&expander, 2, false), __FILE__, __LINE__);
    kct_unit_test_check(3u == mock->write_count, __FILE__, __LINE__);
    kct_unit_test_check(!mock->mutex_locked, __FILE__, __LINE__);

    // Release the simulated I2C device and mutex.
    kct_unit_test_check(ESP_OK == kct_io_expanders_tca9554_deinitialize(&expander), __FILE__, __LINE__);
    kct_unit_test_check(!expander.initialized && expander.device_handle == NULL && expander.transaction_mutex == NULL,
        __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_register_operations();
    return 0;
}

// End of file.
