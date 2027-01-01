///
/// @file kct_display_with_mcu_devices_serial_common_test.c
///
/// @brief Check shared SPI and QSPI queue and pin handling.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <string.h>

#include "kct_unit_test_check.h"
#include "kct_display_with_mcu_devices_serial_common.h"
#include "kct_display_with_mcu_devices_control_gpio.h"
#include "kct_resource_configuration.h"
#include "esp_memory_utils.h"

struct kct_mock_spi_device
{
    int unused;
};

typedef struct
{
    struct kct_mock_spi_device device;
    spi_transaction_t *queued;
    spi_transaction_t *completed;
    esp_err_t queue_result;
    esp_err_t wait_result;
    const void *non_dma;
    unsigned pin_call;
    unsigned fail_at;
    unsigned inactive_level;
    esp_err_t add_result, remove_result, free_result;
    unsigned bus_calls;
    bool expect_quad;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture;
    return &fixture;
}

bool esp_ptr_dma_capable(const void *pointer)
{
    kct_test_fixture *mock = kct_get_fixture();
    return pointer != mock->non_dma;
}

esp_err_t spi_device_queue_trans(spi_device_handle_t handle, spi_transaction_t *transaction, TickType_t ticks)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(handle == &mock->device && ticks == 0u, __FILE__, __LINE__);
    mock->queued = transaction;
    return mock->queue_result;
}

esp_err_t spi_device_get_trans_result(spi_device_handle_t handle, spi_transaction_t **transaction, TickType_t ticks)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(handle == &mock->device && ticks == 7u, __FILE__, __LINE__);
    *transaction = mock->completed;
    return mock->wait_result;
}

esp_err_t gpio_set_direction(gpio_num_t pin, int mode)
{
    kct_test_fixture *mock = kct_get_fixture();
    ++mock->pin_call;
    kct_unit_test_check(mode == GPIO_MODE_OUTPUT, __FILE__, __LINE__);
    kct_unit_test_check((mock->pin_call == 1u && pin == 4) || (mock->pin_call == 3u && pin == 5), __FILE__, __LINE__);
    return mock->pin_call == mock->fail_at ? ESP_FAIL : ESP_OK;
}

esp_err_t gpio_set_level(gpio_num_t pin, unsigned level)
{
    kct_test_fixture *mock = kct_get_fixture();
    ++mock->pin_call;
    kct_unit_test_check((mock->pin_call == 2u && pin == 4 && level == 1u) ||
            (mock->pin_call == 4u && pin == 5 && level == mock->inactive_level),
        __FILE__, __LINE__);
    return mock->pin_call == mock->fail_at ? ESP_FAIL : ESP_OK;
}

esp_err_t spi_bus_initialize(spi_host_device_t host, const spi_bus_config_t *config, int dma)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(host == SPI3_HOST && dma == SPI_DMA_CH_AUTO && config->mosi_io_num == 1 &&
            config->sclk_io_num == 2 && config->miso_io_num == (mock->expect_quad ? 3 : -1) &&
            config->quadwp_io_num == (mock->expect_quad ? 4 : -1) &&
            config->quadhd_io_num == (mock->expect_quad ? 5 : -1),
        __FILE__, __LINE__);
    ++mock->bus_calls;
    return ESP_OK;
}

esp_err_t spi_bus_add_device(spi_host_device_t host, const spi_device_interface_config_t *config,
    spi_device_handle_t *handle)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(host == SPI3_HOST && config->queue_size == (mock->expect_quad ? 2 : 1) &&
            config->spics_io_num == 6 && config->flags == SPI_DEVICE_HALFDUPLEX,
        __FILE__, __LINE__);
    ++mock->bus_calls;
    if(mock->add_result == ESP_OK)
    {
        *handle = &mock->device;
    }
    return mock->add_result;
}

esp_err_t spi_bus_remove_device(spi_device_handle_t handle)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(handle == &mock->device, __FILE__, __LINE__);
    ++mock->bus_calls;
    return mock->remove_result;
}

esp_err_t spi_bus_free(spi_host_device_t host)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(host == SPI3_HOST, __FILE__, __LINE__);
    ++mock->bus_calls;
    return mock->free_result;
}

static void test_bus_lifecycle(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_display_with_mcu_devices display = {0};
    display.configuration.qspi_host = 2u;
    display.configuration.data_gpio_number = 1;
    display.configuration.clock_gpio_number = 2;
    display.configuration.qspi_data1_gpio_number = 3;
    display.configuration.qspi_data2_gpio_number = 4;
    display.configuration.qspi_data3_gpio_number = 5;
    display.configuration.chip_select_gpio_number = 6;
    for(unsigned quad = 0u; quad < 2u; quad++)
    {
        mock->bus_calls = 0u;
        mock->expect_quad = quad != 0u;
        mock->add_result = ESP_FAIL;
        kct_unit_test_check(
            kct_display_with_mcu_devices_serial_common_open_bus(&display, mock->expect_quad) == ESP_FAIL &&
                display.qspi_bus_owned && display.qspi_device == NULL,
            __FILE__, __LINE__);
        kct_unit_test_check(kct_display_with_mcu_devices_serial_common_close_bus(&display) == ESP_OK &&
                !display.qspi_bus_owned && mock->bus_calls == 3u,
            __FILE__, __LINE__);
        mock->add_result = ESP_OK;
        kct_unit_test_check(
            kct_display_with_mcu_devices_serial_common_open_bus(&display, mock->expect_quad) == ESP_OK &&
                display.qspi_device == &mock->device,
            __FILE__, __LINE__);
        mock->remove_result = ESP_FAIL;
        kct_unit_test_check(kct_display_with_mcu_devices_serial_common_close_bus(&display) == ESP_FAIL &&
                display.qspi_bus_owned && display.qspi_device == &mock->device,
            __FILE__, __LINE__);
        mock->remove_result = ESP_OK;
        mock->free_result = ESP_FAIL;
        kct_unit_test_check(kct_display_with_mcu_devices_serial_common_close_bus(&display) == ESP_FAIL &&
                display.qspi_bus_owned && display.qspi_device == NULL,
            __FILE__, __LINE__);
        mock->free_result = ESP_OK;
        kct_unit_test_check(kct_display_with_mcu_devices_serial_common_close_bus(&display) == ESP_OK &&
                !display.qspi_bus_owned && display.qspi_device == NULL,
            __FILE__, __LINE__);
    }
}

/// @brief Verify wire order, odd tails, zero-length fills and untouched destination bytes.
static void test_pixel_helpers(void)
{
    uint16_t source[129];
    uint8_t bytes[sizeof(source) + 2u];
    const uint16_t colours[] = {0x0000u, 0xffffu, 0xf800u, 0x07e0u, 0x001fu, 0x1234u};
    for(size_t i = 0u; i < sizeof(source) / sizeof(source[0]); i++)
    {
        source[i] = (uint16_t)(i * 257u + 0x1234u);
    }

    // An unaligned destination exercises the memcpy-based pair writes.
    for(size_t count = 0u; count <= sizeof(source) / sizeof(source[0]); count++)
    {
        memset(bytes, 0xa5, sizeof(bytes));
        kct_display_with_mcu_devices_serial_common_convert_rgb565(bytes + 1u, source, count);
        for(size_t i = 0u; i < count; i++)
        {
            kct_unit_test_check(bytes[1u + i * 2u] == (uint8_t)(source[i] >> 8u) &&
                    bytes[2u + i * 2u] == (uint8_t)source[i],
                __FILE__, __LINE__);
        }
        kct_unit_test_check(bytes[0] == 0xa5u, __FILE__, __LINE__);
        for(size_t i = count * 2u + 1u; i < sizeof(bytes); i++)
        {
            kct_unit_test_check(bytes[i] == 0xa5u, __FILE__, __LINE__);
        }

        for(size_t c = 0u; c < sizeof(colours) / sizeof(colours[0]); c++)
        {
            memset(bytes, 0xa5, sizeof(bytes));
            kct_display_with_mcu_devices_serial_common_fill_rgb565(bytes + 1u, count, colours[c]);
            for(size_t i = 0u; i < count; i++)
            {
                kct_unit_test_check(bytes[1u + i * 2u] == (uint8_t)(colours[c] >> 8u) &&
                        bytes[2u + i * 2u] == (uint8_t)colours[c],
                    __FILE__, __LINE__);
            }
            kct_unit_test_check(bytes[0] == 0xa5u, __FILE__, __LINE__);
            for(size_t i = count * 2u + 1u; i < sizeof(bytes); i++)
            {
                kct_unit_test_check(bytes[i] == 0xa5u, __FILE__, __LINE__);
            }
        }
    }
}

int main(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    test_pixel_helpers();
    test_bus_lifecycle();
    kct_display_with_mcu_devices display = {0};
    _Alignas(4) uint8_t pixels[20] = {0};

    if(KCT_DISPLAY_NATIVE_ASYNC)
    {
        kct_unit_test_check(kct_display_with_mcu_devices_serial_common_async_validate(&display, pixels, 4u) ==
                ESP_ERR_INVALID_STATE,
            __FILE__, __LINE__);
        display.qspi_device = &mock->device;
        kct_unit_test_check(kct_display_with_mcu_devices_serial_common_async_validate(&display, pixels, 0u) ==
                ESP_ERR_INVALID_SIZE,
            __FILE__, __LINE__);
        kct_unit_test_check(kct_display_with_mcu_devices_serial_common_async_validate(&display, pixels, 20u) ==
                ESP_ERR_INVALID_SIZE,
            __FILE__, __LINE__);
        kct_unit_test_check(kct_display_with_mcu_devices_serial_common_async_validate(&display, pixels, 6u) ==
                ESP_ERR_INVALID_SIZE,
            __FILE__, __LINE__);
        kct_unit_test_check(kct_display_with_mcu_devices_serial_common_async_validate(&display, NULL, 4u) ==
                ESP_ERR_INVALID_ARG,
            __FILE__, __LINE__);
        kct_unit_test_check(kct_display_with_mcu_devices_serial_common_async_validate(&display, pixels + 1, 4u) ==
                ESP_ERR_INVALID_ARG,
            __FILE__, __LINE__);
        mock->non_dma = pixels + 3;
        kct_unit_test_check(kct_display_with_mcu_devices_serial_common_async_validate(&display, pixels, 4u) ==
                ESP_ERR_INVALID_ARG,
            __FILE__, __LINE__);
        mock->non_dma = pixels;
        kct_unit_test_check(kct_display_with_mcu_devices_serial_common_async_validate(&display, pixels, 4u) ==
                ESP_ERR_INVALID_ARG,
            __FILE__, __LINE__);
        mock->non_dma = NULL;
        kct_unit_test_check(kct_display_with_mcu_devices_serial_common_async_validate(&display, pixels, 4u) == ESP_OK,
            __FILE__, __LINE__);
    }
    else
    {
        kct_unit_test_check(kct_display_with_mcu_devices_serial_common_async_validate(&display, pixels, 4u) ==
                ESP_ERR_NOT_SUPPORTED,
            __FILE__, __LINE__);
        display.qspi_device = &mock->device;
    }
    kct_display_with_mcu_devices_transfer transfer = {0};
    transfer.transaction.base.length = 32u;
    mock->queue_result = ESP_ERR_TIMEOUT;
    kct_unit_test_check(kct_display_with_mcu_devices_serial_common_async_queue(&display, &transfer) == ESP_ERR_TIMEOUT,
        __FILE__, __LINE__);
    kct_unit_test_check(display.async_transfer == NULL && transfer.transaction.base.length == 0u, __FILE__, __LINE__);
    transfer.transaction.base.length = 32u;
    mock->queue_result = ESP_OK;
    kct_unit_test_check(kct_display_with_mcu_devices_serial_common_async_queue(&display, &transfer) == ESP_OK, __FILE__,
        __LINE__);
    kct_unit_test_check(mock->queued == &transfer.transaction.base && display.async_transfer == &transfer, __FILE__,
        __LINE__);
    mock->wait_result = ESP_ERR_TIMEOUT;
    kct_unit_test_check(kct_display_with_mcu_devices_serial_common_async_wait(&display, 7u) == ESP_ERR_TIMEOUT,
        __FILE__, __LINE__);
    kct_unit_test_check(display.async_transfer == &transfer && transfer.transaction.base.length == 32u, __FILE__,
        __LINE__);
    mock->wait_result = ESP_OK;
    spi_transaction_t unexpected = {0};
    mock->completed = &unexpected;
    kct_unit_test_check(kct_display_with_mcu_devices_serial_common_async_wait(&display, 7u) == ESP_ERR_INVALID_STATE,
        __FILE__, __LINE__);
    kct_unit_test_check(display.async_transfer == &transfer, __FILE__, __LINE__);
    mock->completed = mock->queued;
    kct_unit_test_check(kct_display_with_mcu_devices_serial_common_async_wait(&display, 7u) == ESP_OK, __FILE__,
        __LINE__);
    kct_unit_test_check(display.async_transfer == NULL && transfer.transaction.base.length == 0u, __FILE__, __LINE__);

    display.configuration.reset_gpio_number = GPIO_NUM_NC;
    kct_unit_test_check(kct_display_with_mcu_devices_initialize_control_pins(&display.configuration) == ESP_OK &&
            mock->pin_call == 0u,
        __FILE__, __LINE__);
    display.configuration.reset_gpio_number = 4;
    kct_unit_test_check(kct_display_with_mcu_devices_initialize_control_pins(&display.configuration) == ESP_OK &&
            mock->pin_call == 2u,
        __FILE__, __LINE__);
    display.configuration.reset_gpio_number = GPIO_NUM_NC;
    display.configuration.backlight_gpio_configured = true;
    display.configuration.backlight_gpio_number = 5;
    display.configuration.backlight_active_level = 0u;
    mock->inactive_level = 1u;
    kct_unit_test_check(kct_display_with_mcu_devices_initialize_control_pins(&display.configuration) == ESP_OK &&
            mock->pin_call == 4u,
        __FILE__, __LINE__);
    display.configuration.reset_gpio_number = 4;
    display.configuration.backlight_active_level = 1u;
    mock->inactive_level = 0u;
    mock->pin_call = 0u;
    kct_unit_test_check(kct_display_with_mcu_devices_initialize_control_pins(&display.configuration) == ESP_OK &&
            mock->pin_call == 4u,
        __FILE__, __LINE__);
    for(mock->fail_at = 1u; mock->fail_at <= 4u; ++mock->fail_at)
    {
        mock->pin_call = 0u;
        kct_unit_test_check(kct_display_with_mcu_devices_initialize_control_pins(&display.configuration) == ESP_FAIL &&
                mock->pin_call == mock->fail_at,
            __FILE__, __LINE__);
    }
    return EXIT_SUCCESS;
}

// End of file.
