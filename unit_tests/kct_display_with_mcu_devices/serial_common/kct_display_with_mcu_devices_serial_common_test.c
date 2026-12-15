///
/// @file kct_display_with_mcu_devices_serial_common_test.c
///
/// @brief Check shared SPI and QSPI queue and pin handling.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_display_with_mcu_devices_serial_common.h"
#include "kct_resource_configuration.h"
#include "esp_memory_utils.h"

static struct kct_mock_spi_device { int unused; } device;
static spi_transaction_t *queued;
static spi_transaction_t *completed;
static esp_err_t queue_result;
static esp_err_t wait_result;
static const void *non_dma;
static unsigned pin_call;
static unsigned fail_at;
static unsigned inactive_level;

bool esp_ptr_dma_capable(const void *pointer)
{
    return pointer != non_dma;
}

esp_err_t spi_device_queue_trans(spi_device_handle_t handle, spi_transaction_t *transaction,
    TickType_t ticks)
{
    kct_unit_test_check(handle == &device && ticks == 0u, __FILE__, __LINE__);
    queued = transaction;
    return queue_result;
}

esp_err_t spi_device_get_trans_result(spi_device_handle_t handle, spi_transaction_t **transaction,
    TickType_t ticks)
{
    kct_unit_test_check(handle == &device && ticks == 7u, __FILE__, __LINE__);
    *transaction = completed;
    return wait_result;
}

esp_err_t gpio_set_direction(gpio_num_t pin, int mode)
{
    ++pin_call;
    kct_unit_test_check(mode == GPIO_MODE_OUTPUT, __FILE__, __LINE__);
    kct_unit_test_check((pin_call == 1u && pin == 4) || (pin_call == 3u && pin == 5),
        __FILE__, __LINE__);
    return pin_call == fail_at ? ESP_FAIL : ESP_OK;
}

esp_err_t gpio_set_level(gpio_num_t pin, unsigned level)
{
    ++pin_call;
    kct_unit_test_check((pin_call == 2u && pin == 4 && level == 1u) ||
        (pin_call == 4u && pin == 5 && level == inactive_level), __FILE__, __LINE__);
    return pin_call == fail_at ? ESP_FAIL : ESP_OK;
}

int main(void)
{
    kct_display_with_mcu_devices display = {0};
    _Alignas(4) uint8_t pixels[20] = {0};

    if(KCT_DISPLAY_NATIVE_ASYNC)
    {
        kct_unit_test_check(
            kct_display_with_mcu_devices_serial_common_async_validate(&display, pixels, 4u) ==
            ESP_ERR_INVALID_STATE,
            __FILE__, __LINE__);
        display.qspi_device = &device;
        kct_unit_test_check(
            kct_display_with_mcu_devices_serial_common_async_validate(&display, pixels, 0u) ==
            ESP_ERR_INVALID_SIZE,
            __FILE__, __LINE__);
        kct_unit_test_check(
            kct_display_with_mcu_devices_serial_common_async_validate(&display, pixels, 20u) ==
            ESP_ERR_INVALID_SIZE,
            __FILE__, __LINE__);
        kct_unit_test_check(
            kct_display_with_mcu_devices_serial_common_async_validate(&display, pixels, 6u) ==
            ESP_ERR_INVALID_SIZE,
            __FILE__, __LINE__);
        kct_unit_test_check(
            kct_display_with_mcu_devices_serial_common_async_validate(&display, NULL, 4u) ==
            ESP_ERR_INVALID_ARG,
            __FILE__, __LINE__);
        kct_unit_test_check(
            kct_display_with_mcu_devices_serial_common_async_validate(&display, pixels + 1, 4u) ==
            ESP_ERR_INVALID_ARG,
            __FILE__, __LINE__);
        non_dma = pixels + 3;
        kct_unit_test_check(
            kct_display_with_mcu_devices_serial_common_async_validate(&display, pixels, 4u) ==
            ESP_ERR_INVALID_ARG,
            __FILE__, __LINE__);
        non_dma = pixels;
        kct_unit_test_check(
            kct_display_with_mcu_devices_serial_common_async_validate(&display, pixels, 4u) ==
            ESP_ERR_INVALID_ARG,
            __FILE__, __LINE__);
        non_dma = NULL;
        kct_unit_test_check(
            kct_display_with_mcu_devices_serial_common_async_validate(&display, pixels, 4u) == ESP_OK,
            __FILE__, __LINE__);
    }
    else
    {
        kct_unit_test_check(
            kct_display_with_mcu_devices_serial_common_async_validate(&display, pixels, 4u) ==
            ESP_ERR_NOT_SUPPORTED,
            __FILE__, __LINE__);
        display.qspi_device = &device;
    }
    kct_display_with_mcu_devices_transfer transfer = {0};
    transfer.transaction.base.length = 32u;
    queue_result = ESP_ERR_TIMEOUT;
    kct_unit_test_check(
        kct_display_with_mcu_devices_serial_common_async_queue(&display, &transfer) == ESP_ERR_TIMEOUT,
        __FILE__, __LINE__);
    kct_unit_test_check(display.async_transfer == NULL && transfer.transaction.base.length == 0u,
        __FILE__, __LINE__);
    transfer.transaction.base.length = 32u;
    queue_result = ESP_OK;
    kct_unit_test_check(
        kct_display_with_mcu_devices_serial_common_async_queue(&display, &transfer) == ESP_OK,
        __FILE__, __LINE__);
    kct_unit_test_check(queued == &transfer.transaction.base && display.async_transfer == &transfer,
        __FILE__, __LINE__);
    wait_result = ESP_ERR_TIMEOUT;
    kct_unit_test_check(
        kct_display_with_mcu_devices_serial_common_async_wait(&display, 7u) == ESP_ERR_TIMEOUT,
        __FILE__, __LINE__);
    kct_unit_test_check(display.async_transfer == &transfer && transfer.transaction.base.length == 32u,
        __FILE__, __LINE__);
    wait_result = ESP_OK;
    spi_transaction_t unexpected = {0};
    completed = &unexpected;
    kct_unit_test_check(
        kct_display_with_mcu_devices_serial_common_async_wait(&display, 7u) == ESP_ERR_INVALID_STATE,
        __FILE__, __LINE__);
    kct_unit_test_check(display.async_transfer == &transfer, __FILE__, __LINE__);
    completed = queued;
    kct_unit_test_check(kct_display_with_mcu_devices_serial_common_async_wait(&display, 7u) == ESP_OK,
        __FILE__, __LINE__);
    kct_unit_test_check(display.async_transfer == NULL && transfer.transaction.base.length == 0u,
        __FILE__, __LINE__);

    display.configuration.reset_gpio_number = GPIO_NUM_NC;
    kct_unit_test_check(
        kct_display_with_mcu_devices_serial_common_initialize_pins(&display) == ESP_OK && pin_call == 0u,
        __FILE__, __LINE__);
    display.configuration.reset_gpio_number = 4;
    display.configuration.backlight_gpio_configured = true;
    display.configuration.backlight_gpio_number = 5;
    display.configuration.backlight_active_level = 0u;
    inactive_level = 1u;
    kct_unit_test_check(
        kct_display_with_mcu_devices_serial_common_initialize_pins(&display) == ESP_OK && pin_call == 4u,
        __FILE__, __LINE__);
    display.configuration.backlight_active_level = 1u;
    inactive_level = 0u;
    pin_call = 0u;
    kct_unit_test_check(
        kct_display_with_mcu_devices_serial_common_initialize_pins(&display) == ESP_OK && pin_call == 4u,
        __FILE__, __LINE__);
    for(fail_at = 1u; fail_at <= 4u; ++fail_at)
    {
        pin_call = 0u;
        kct_unit_test_check(
            kct_display_with_mcu_devices_serial_common_initialize_pins(&display) ==
            ESP_FAIL && pin_call == fail_at,
            __FILE__, __LINE__);
    }
    return EXIT_SUCCESS;
}

// End of file.
