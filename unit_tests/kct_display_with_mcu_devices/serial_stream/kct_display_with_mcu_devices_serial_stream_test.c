///
/// @file kct_display_with_mcu_devices_serial_stream_test.c
///
/// @brief Check SPI and QSPI wire bytes, chunk boundaries and DMA buffer reuse.
///
/// License: GPL-3.0-or-later
///

#include <string.h>

#include "kct_unit_test_check.h"
#include "kct_display_with_mcu_devices_qspi.h"
#include "kct_display_with_mcu_devices_spi.h"
#include "kct_resource_configuration.h"
#include "kct_esp_microcontrollers.h"
#include "esp_heap_caps.h"
#include "esp_memory_utils.h"

enum
{
    CAPACITY = 256,
    MAX_PIXELS = 650
};

struct kct_mock_spi_device
{
    int unused;
};

typedef struct
{
    struct kct_mock_spi_device device;
    uint8_t expected[MAX_PIXELS * 2u];
    uint8_t buffers[2][512];
    uint16_t pixels[MAX_PIXELS];
    size_t expected_length, received, pending, allocations, queue_submissions;
    bool acquired, qspi_header;
    spi_transaction_t *queued[2];
    size_t fail_queue_after, fail_collection_after, collection_failures, collections;
    bool inject_queue_failure, inject_collection_failure, expect_terminator;
    size_t terminators;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture;
    return &fixture;
}

static void check_transaction(const spi_transaction_t *transaction)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(mock->acquired && transaction->length % 8u == 0u, __FILE__, __LINE__);
    const size_t length = transaction->length / 8u;
    const uint8_t *data =
        (transaction->flags & SPI_TRANS_USE_TXDATA) != 0u ? transaction->tx_data : transaction->tx_buffer;
    if(mock->qspi_header)
    {
        const uint8_t header[] = {0x32u, 0u, 0x3cu, 0u};
        kct_unit_test_check(length == sizeof(header) && memcmp(data, header, length) == 0, __FILE__, __LINE__);
        kct_unit_test_check((transaction->flags & SPI_TRANS_CS_KEEP_ACTIVE) != 0u, __FILE__, __LINE__);
        mock->qspi_header = false;
        return;
    }

    kct_unit_test_check(length > 0u && length <= mock->expected_length - mock->received, __FILE__, __LINE__);
    kct_unit_test_check(memcmp(data, mock->expected + mock->received, length) == 0, __FILE__, __LINE__);
    mock->received += length;
    kct_unit_test_check(
        ((transaction->flags & SPI_TRANS_CS_KEEP_ACTIVE) != 0u) == (mock->received < mock->expected_length), __FILE__,
        __LINE__);
}

esp_err_t spi_device_acquire_bus(spi_device_handle_t handle, TickType_t ticks)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(handle == &mock->device && ticks == portMAX_DELAY && !mock->acquired, __FILE__, __LINE__);
    mock->acquired = true;
    return ESP_OK;
}

void spi_device_release_bus(spi_device_handle_t handle)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(handle == &mock->device && mock->acquired && mock->pending == 0u, __FILE__, __LINE__);
    mock->acquired = false;
}

esp_err_t spi_device_polling_transmit(spi_device_handle_t handle, spi_transaction_t *transaction)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(handle == &mock->device && mock->pending == 0u, __FILE__, __LINE__);
    if(mock->expect_terminator && !mock->qspi_header)
    {
        kct_unit_test_check(
            transaction->length == 16u && (transaction->flags & SPI_TRANS_CS_KEEP_ACTIVE) == 0u, __FILE__, __LINE__);
        const uint8_t *data = transaction->tx_buffer;
        kct_unit_test_check(data[0] == 0u && data[1] == 0u, __FILE__, __LINE__);
        mock->terminators++;
    }
    else
    {
        check_transaction(transaction);
    }
    return ESP_OK;
}

esp_err_t spi_device_queue_trans(spi_device_handle_t handle, spi_transaction_t *transaction, TickType_t ticks)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(
        handle == &mock->device && ticks == portMAX_DELAY && mock->acquired && mock->pending < 2u, __FILE__, __LINE__);
    if(mock->inject_queue_failure && mock->queue_submissions == mock->fail_queue_after)
    {
        mock->inject_queue_failure = false;
        return ESP_ERR_NO_MEM;
    }
    mock->queued[mock->pending++] = transaction;
    mock->queue_submissions++;
    return ESP_OK;
}

esp_err_t spi_device_get_trans_result(spi_device_handle_t handle, spi_transaction_t **transaction, TickType_t ticks)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(handle == &mock->device && ticks == portMAX_DELAY && mock->pending > 0u, __FILE__, __LINE__);
    if(mock->inject_collection_failure && mock->collections == mock->fail_collection_after &&
        mock->collection_failures > 0u)
    {
        mock->collection_failures--;
        return ESP_ERR_TIMEOUT;
    }
    mock->collections++;
    // Observe the bytes only at completion, detecting premature DMA-buffer reuse.
    *transaction = mock->queued[0];
    check_transaction(*transaction);
    mock->queued[0] = mock->queued[1];
    mock->pending--;
    return ESP_OK;
}

// These tests exercise transfer logic, not ESP-IDF resource setup or heap sizing.
esp_err_t spi_bus_initialize(spi_host_device_t host, const spi_bus_config_t *configuration, int dma_channel)
{
    (void)host;
    (void)configuration;
    (void)dma_channel;
    return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t spi_bus_add_device(spi_host_device_t host, const spi_device_interface_config_t *configuration,
    spi_device_handle_t *handle)
{
    (void)host;
    (void)configuration;
    (void)handle;
    return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t spi_bus_remove_device(spi_device_handle_t handle)
{
    (void)handle;
    return ESP_OK;
}

esp_err_t spi_bus_free(spi_host_device_t host)
{
    (void)host;
    return ESP_OK;
}

esp_err_t gpio_set_direction(gpio_num_t pin, int mode)
{
    (void)pin;
    (void)mode;
    return ESP_OK;
}

esp_err_t gpio_set_level(gpio_num_t pin, unsigned level)
{
    (void)pin;
    (void)level;
    return ESP_OK;
}

esp_err_t gpio_reset_pin(gpio_num_t pin)
{
    (void)pin;
    return ESP_OK;
}

void vTaskDelay(TickType_t ticks)
{
    (void)ticks;
}

bool esp_ptr_dma_capable(const void *pointer)
{
    return pointer != NULL;
}

size_t heap_caps_get_free_size(uint32_t capabilities)
{
    (void)capabilities;
    return 65536u;
}

size_t heap_caps_get_largest_free_block(uint32_t capabilities)
{
    (void)capabilities;
    return CAPACITY;
}

void *heap_caps_malloc(size_t size, uint32_t caps)
{
    kct_test_fixture *mock = kct_get_fixture();
    (void)caps;
    void *buffer = malloc(size);
    kct_unit_test_check(buffer != NULL, __FILE__, __LINE__);
    mock->allocations++;
    memset(buffer, 0xa5, size);
    return buffer;
}

void heap_caps_free(void *pointer)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(mock->allocations > 0u, __FILE__, __LINE__);
    mock->allocations--;
    free(pointer);
}

esp_err_t kct_esp_microcontrollers_choose_adaptive_buffer_size(size_t free_bytes, size_t largest_block_bytes,
    const kct_esp_microcontrollers_adaptive_buffer_request *request, size_t *selected_bytes)
{
    (void)free_bytes;
    size_t size = request->preferred_bytes < largest_block_bytes ? request->preferred_bytes : largest_block_bytes;
    size -= size % request->alignment_bytes;
    *selected_bytes = size;
    return size >= request->minimum_bytes ? ESP_OK : ESP_ERR_NO_MEM;
}

/// @brief Test fill, native pixel conversion and raw wire bytes for the selected transport.
static void test_stream(kct_display_with_mcu_devices *display, bool quad, size_t count, unsigned mode)
{
    kct_test_fixture *mock = kct_get_fixture();
    mock->expected_length = count * 2u;
    mock->received = 0u;
    mock->queue_submissions = 0u;
    mock->qspi_header = quad && count > 0u;
    const uint16_t colour = 0x12e7u;
    for(size_t i = 0u; i < count; i++)
    {
        mock->pixels[i] = (uint16_t)(i * 713u + 0x8101u);
        const uint16_t pixel = mode == 0u ? colour : mock->pixels[i];
        mock->expected[2u * i] = (uint8_t)(pixel >> 8u);
        mock->expected[2u * i + 1u] = (uint8_t)pixel;
    }

    esp_err_t result;
    if(mode == 0u)
    {
        result = quad ? kct_display_with_mcu_devices_qspi_fill_pixels(display, colour, count) :
                        kct_display_with_mcu_devices_spi_fill_pixels(display, colour, count);
    }
    else if(mode == 1u)
    {
        result = quad ? kct_display_with_mcu_devices_qspi_write_rgb565(display, mock->pixels, count) :
                        kct_display_with_mcu_devices_spi_write_rgb565(display, mock->pixels, count);
    }
    else
    {
        result = quad ? kct_display_with_mcu_devices_qspi_write_data(display, mock->expected, mock->expected_length) :
                        kct_display_with_mcu_devices_spi_write_data(display, mock->expected, mock->expected_length);
    }
    kct_unit_test_check(result == ESP_OK && mock->received == mock->expected_length && !mock->qspi_header &&
            !mock->acquired && mock->pending == 0u,
        __FILE__, __LINE__);
    const bool should_queue = quad && display->qspi_fast_transfers_enabled && display->qspi_scratch_buffer == NULL &&
        display->qspi_dma_buffers[1] != NULL && mock->expected_length > display->qspi_dma_capacity_bytes;
    kct_unit_test_check((mock->queue_submissions > 0u) == should_queue, __FILE__, __LINE__);
}

/// @brief A failed collection leaves the descriptor and DMA buffer borrowed until a later success.
static void test_failed_queue(kct_display_with_mcu_devices *display, bool queue_failure, size_t failure_after,
    size_t count, bool terminate)
{
    kct_test_fixture *mock = kct_get_fixture();
    mock->expected_length = count * 2u;
    mock->received = 0u;
    mock->queue_submissions = 0u;
    mock->collections = 0u;
    mock->terminators = 0u;
    mock->qspi_header = true;
    mock->inject_queue_failure = queue_failure;
    mock->inject_collection_failure = !queue_failure;
    mock->fail_queue_after = failure_after;
    mock->fail_collection_after = failure_after;
    mock->collection_failures = 3u;
    mock->expect_terminator = terminate;
    for(size_t i = 0u; i < mock->expected_length; i += 2u)
    {
        mock->expected[i] = 0x12u;
        mock->expected[i + 1u] = 0xe7u;
    }

    esp_err_t result = kct_display_with_mcu_devices_qspi_fill_pixels(display, 0x12e7u, count);
    kct_unit_test_check(result == (queue_failure ? ESP_ERR_NO_MEM : ESP_ERR_TIMEOUT), __FILE__, __LINE__);
    kct_unit_test_check(!mock->acquired && !mock->qspi_header && mock->pending == 0u, __FILE__, __LINE__);
    kct_unit_test_check(mock->collections == mock->queue_submissions, __FILE__, __LINE__);
    kct_unit_test_check(mock->terminators == (terminate ? 1u : 0u), __FILE__, __LINE__);
    if(!terminate)
    {
        kct_unit_test_check(mock->received == mock->expected_length, __FILE__, __LINE__);
    }
    mock->inject_queue_failure = false;
    mock->inject_collection_failure = false;
    mock->expect_terminator = false;
}

int main(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    const size_t counts[] = {0u, 1u, 2u, 3u, 127u, 128u, 129u, 255u, 256u, 257u, 650u};
    kct_display_with_mcu_devices display = {0};
    display.qspi_device = &mock->device;
    for(unsigned path = 0u; path < 4u; path++)
    {
        const bool quad = path != 0u;
        // SPI exercises allocation/reuse policy; QSPI exercises borrowed, owned and temporary paths.
        if(path == 1u)
        {
            display.qspi_scratch_buffer = mock->buffers[0];
        }
        else if(path == 2u)
        {
            display.qspi_scratch_buffer = NULL;
            display.qspi_fast_transfers_enabled = true;
            display.qspi_dma_buffers[0] = mock->buffers[0];
            display.qspi_dma_buffers[1] = KCT_QSPI_BUFFER_COUNT == 2u ? mock->buffers[1] : NULL;
            display.qspi_dma_capacity_bytes = CAPACITY;
        }
        else if(path == 3u)
        {
            display.qspi_fast_transfers_enabled = false;
            display.qspi_dma_buffers[0] = NULL;
            display.qspi_dma_buffers[1] = NULL;
            display.qspi_dma_capacity_bytes = 0u;
        }
        for(size_t i = 0u; i < sizeof(counts) / sizeof(counts[0]); i++)
        {
            for(unsigned mode = 0u; mode < 3u; mode++)
            {
                test_stream(&display, quad, counts[i], mode);
            }
        }
        if(path == 0u && display.qspi_dma_buffers[0] != NULL)
        {
            heap_caps_free(display.qspi_dma_buffers[0]);
            display.qspi_dma_buffers[0] = NULL;
            display.qspi_dma_capacity_bytes = 0u;
        }
        kct_unit_test_check(mock->allocations == 0u, __FILE__, __LINE__);
    }

    // Verify the new bounded fill path leaves unused persistent-buffer bytes untouched.
    if(KCT_SPI_REUSE_BUFFER)
    {
        memset(mock->buffers, 0xa5, sizeof(mock->buffers));
        display.qspi_dma_buffers[0] = mock->buffers[0];
        display.qspi_dma_capacity_bytes = CAPACITY;
        test_stream(&display, false, 3u, 0u);
        for(size_t i = 6u; i < sizeof(mock->buffers[0]); i++)
        {
            kct_unit_test_check(mock->buffers[0][i] == 0xa5u, __FILE__, __LINE__);
        }
    }
    memset(mock->buffers, 0xa5, sizeof(mock->buffers));
    display.qspi_fast_transfers_enabled = true;
    display.qspi_dma_capacity_bytes = CAPACITY;
    display.qspi_dma_buffers[0] = mock->buffers[0];
    display.qspi_dma_buffers[1] = KCT_QSPI_BUFFER_COUNT == 2u ? mock->buffers[1] : NULL;
    test_stream(&display, true, 3u, 0u);
    for(size_t i = 6u; i < sizeof(mock->buffers[0]); i++)
    {
        kct_unit_test_check(mock->buffers[0][i] == 0xa5u, __FILE__, __LINE__);
    }
    if(KCT_QSPI_BUFFER_COUNT == 2u)
    {
        test_stream(&display, true, 129u, 0u);
        for(size_t i = 2u; i < sizeof(mock->buffers[1]); i++)
        {
            kct_unit_test_check(mock->buffers[1][i] == 0xa5u, __FILE__, __LINE__);
        }
    }
    if(KCT_QSPI_BUFFER_COUNT == 2u)
    {
        test_failed_queue(&display, true, 0u, 650u, true);
        test_failed_queue(&display, true, 1u, 650u, true);
        test_failed_queue(&display, false, 0u, 650u, true);
        // Both chunks are queued already when collection fails. The final chunk releases CS.
        test_failed_queue(&display, false, 0u, 129u, false);
        test_stream(&display, true, 650u, 0u);
    }
    return EXIT_SUCCESS;
}

// End of file.
