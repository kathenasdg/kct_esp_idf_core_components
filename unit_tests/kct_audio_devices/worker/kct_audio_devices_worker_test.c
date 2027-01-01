///
/// @file kct_audio_devices_worker_test.c
///
/// @brief Exercise the real audio worker on a second thread with controlled queue and I2S behaviour.
///
/// License: GPL-3.0-or-later
///

#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>

#include "freertos/queue.h"
#include "kct_audio_devices_worker.h"
#include "kct_audio_devices.h"
#include "kct_task_configuration.h"
#include "kct_unit_test_check.h"

struct kct_mock_queue
{
    pthread_mutex_t lock;
    pthread_cond_t changed;
    size_t count;
    size_t bytes;
    uint8_t data[];
};

typedef struct
{
    pthread_t thread;
    pthread_t owner;
    void (*entry)(void *);
    void *argument;
    bool started;
    bool fail_create;
    bool fail_open;
    bool fail_close;
    bool wide;
    atomic_bool hold;
    atomic_bool stalled;
    atomic_bool bad_write;
    atomic_bool no_progress;
    atomic_int written;
    uint8_t output[4096];
} kct_fixture;

static kct_fixture *fixture(void)
{
    static kct_fixture state;
    return &state;
}

QueueHandle_t xQueueCreate(size_t capacity, size_t bytes)
{
    kct_unit_test_check(capacity == 8, __FILE__, __LINE__);
    QueueHandle_t queue = calloc(1, sizeof(*queue) + capacity * bytes);
    kct_unit_test_check(queue != NULL, __FILE__, __LINE__);
    queue->bytes = bytes;
    pthread_mutex_init(&queue->lock, NULL);
    pthread_cond_init(&queue->changed, NULL);
    return queue;
}

int xQueueSend(QueueHandle_t queue, const void *item, TickType_t wait)
{
    pthread_mutex_lock(&queue->lock);
    while(queue->count == 8 && wait)
    {
        pthread_cond_wait(&queue->changed, &queue->lock);
    }
    int sent = queue->count < 8;
    if(sent)
    {
        memcpy(queue->data + queue->count++ * queue->bytes, item, queue->bytes);
        pthread_cond_signal(&queue->changed);
    }
    pthread_mutex_unlock(&queue->lock);
    return sent;
}

int xQueueReceive(QueueHandle_t queue, void *item, TickType_t wait)
{
    pthread_mutex_lock(&queue->lock);
    while(queue->count == 0 && wait)
    {
        pthread_cond_wait(&queue->changed, &queue->lock);
    }
    int received = queue->count > 0;
    if(received)
    {
        memcpy(item, queue->data, queue->bytes);
        memmove(queue->data, queue->data + queue->bytes, --queue->count * queue->bytes);
        pthread_cond_signal(&queue->changed);
    }
    pthread_mutex_unlock(&queue->lock);
    return received;
}

void vQueueDelete(QueueHandle_t queue)
{
    pthread_cond_destroy(&queue->changed);
    pthread_mutex_destroy(&queue->lock);
    free(queue);
}

static void *run(void *argument)
{
    kct_fixture *mock = argument;
    mock->owner = pthread_self();
    mock->entry(mock->argument);
    return NULL;
}

int xTaskCreatePinnedToCore(void (*entry)(void *), const char *name, unsigned stack, void *argument,
    unsigned priority, TaskHandle_t *handle, BaseType_t core)
{
    kct_fixture *mock = fixture();
    kct_unit_test_check(name && stack == 4096 && priority == 6 && !handle, __FILE__, __LINE__);
    kct_unit_test_check(core == kct_task_configuration_resolve_core(KCT_AUDIO_TASK_CORE), __FILE__, __LINE__);
    if(mock->fail_create)
    {
        return pdFALSE;
    }
    mock->entry = entry;
    mock->argument = argument;
    mock->started = true;
    kct_unit_test_check(pthread_create(&mock->thread, NULL, run, mock) == 0, __FILE__, __LINE__);
    return pdPASS;
}

void vTaskDelay(TickType_t ticks)
{
    kct_unit_test_check(ticks == 1, __FILE__, __LINE__);
    sched_yield();
}

void vTaskDelete(TaskHandle_t handle)
{
    kct_unit_test_check(!handle, __FILE__, __LINE__);
}

static void join_worker(void)
{
    kct_unit_test_check(fixture()->started && pthread_join(fixture()->thread, NULL) == 0, __FILE__, __LINE__);
    fixture()->started = false;
}

esp_err_t kct_audio_devices_initialize_from_build_profile(kct_audio_devices *device)
{
    kct_fixture *mock = fixture();
    device->configuration.bits_per_sample = mock->wide ? 32 : 16;
    device->configuration.channels = mock->wide ? 1 : 2;
    device->configuration.output_enabled = true;
    device->configuration.input_enabled = true;
    return mock->fail_open ? ESP_ERR_NOT_SUPPORTED : ESP_OK;
}

esp_err_t kct_audio_devices_deinitialize(kct_audio_devices *device)
{
    kct_unit_test_check(device != NULL && pthread_equal(pthread_self(), fixture()->owner), __FILE__, __LINE__);
    if(fixture()->fail_close)
    {
        fixture()->fail_close = false;
        return ESP_FAIL;
    }
    return ESP_OK;
}

esp_err_t kct_audio_devices_write(kct_audio_devices *device, const uint8_t *pcm, size_t bytes, size_t *written,
    uint32_t timeout)
{
    kct_fixture *mock = fixture();
    kct_unit_test_check(device && pthread_equal(pthread_self(), mock->owner) && timeout == 20 && bytes >= 4,
        __FILE__, __LINE__);
    if(mock->hold)
    {
        mock->stalled = true;
        while(mock->hold)
        {
            sched_yield();
        }
    }
    if(atomic_exchange(&mock->no_progress, false))
    {
        *written = 0u;
        return ESP_OK;
    }
    if(atomic_exchange(&mock->bad_write, false))
    {
        *written = bytes + 1;
        return ESP_OK;
    }
    size_t offset = mock->written;
    kct_unit_test_check(offset + 4 <= sizeof(mock->output), __FILE__, __LINE__);
    memcpy(mock->output + offset, pcm, 4);
    *written = 4;
    mock->written += 4;
    return bytes > 4 ? ESP_ERR_TIMEOUT : ESP_OK;
}

esp_err_t kct_audio_devices_read(kct_audio_devices *device, uint8_t *pcm, size_t bytes, size_t *received,
    uint32_t timeout)
{
    kct_unit_test_check(device && pthread_equal(pthread_self(), fixture()->owner) && bytes == 8 && timeout == 20,
        __FILE__, __LINE__);
    memset(pcm, 0x5a, 4);
    *received = 4;
    return ESP_ERR_TIMEOUT;
}

static void wait_bytes(int count)
{
    while(fixture()->written < count)
    {
        sched_yield();
    }
}

/// @brief Queue saturation must not leak a block or retain the caller's sample buffer.
static void test_playback(void)
{
    kct_audio_devices_worker *worker = NULL;
    kct_fixture *mock = fixture();
    kct_unit_test_check(kct_audio_devices_worker_start(&worker) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_audio_devices_worker_set_volume(worker, 101) == ESP_ERR_INVALID_ARG, __FILE__, __LINE__);
    int16_t pcm[] = {-32000, 32000, -200, 200};
    const int16_t expected[] = {-16000, 16000, -100, 100, -16000, 16000};
    uint8_t *data = (uint8_t *)pcm;
    kct_unit_test_check(kct_audio_devices_worker_submit_pcm(worker, data, 3) == ESP_ERR_INVALID_SIZE,
        __FILE__, __LINE__);
    kct_unit_test_check(kct_audio_devices_worker_submit_pcm(worker, data, KCT_AUDIO_PCM_BYTES + 4u) ==
        ESP_ERR_INVALID_SIZE,
        __FILE__, __LINE__);
    kct_unit_test_check(kct_audio_devices_worker_submit_pcm(worker, data, 8) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_audio_devices_worker_submit_pcm(worker, data, 4) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_audio_devices_worker_submit_pcm(worker, data, 4) == ESP_ERR_TIMEOUT, __FILE__, __LINE__);
    memset(pcm, 0, sizeof(pcm));
    kct_unit_test_check(kct_audio_devices_worker_set_volume(worker, 50) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_audio_devices_worker_play(worker) == ESP_OK, __FILE__, __LINE__);
    wait_bytes(12);
    kct_unit_test_check(memcmp(mock->output, expected, sizeof(expected)) == 0, __FILE__, __LINE__);

    mock->hold = true;
    kct_unit_test_check(kct_audio_devices_worker_submit_pcm(worker, data, 4) == ESP_OK, __FILE__, __LINE__);
    while(!mock->stalled)
    {
        sched_yield();
    }
    for(unsigned i = 0; i < 8; ++i)
    {
        kct_unit_test_check(kct_audio_devices_worker_set_mute(worker, true) == ESP_OK, __FILE__, __LINE__);
    }
    kct_unit_test_check(kct_audio_devices_worker_submit_pcm(worker, data, 4) == ESP_ERR_TIMEOUT, __FILE__, __LINE__);
    kct_unit_test_check(kct_audio_devices_worker_play(worker) == ESP_ERR_TIMEOUT, __FILE__, __LINE__);
    mock->hold = false;
    wait_bytes(16);
    while(kct_audio_devices_worker_stop(worker) == ESP_ERR_TIMEOUT)
    {
        sched_yield();
    }
    pcm[0] = 1234;
    while(kct_audio_devices_worker_submit_pcm(worker, data, 4) == ESP_ERR_TIMEOUT)
    {
        sched_yield();
    }
    esp_err_t result;
    do
    {
        result = kct_audio_devices_worker_play(worker);
        sched_yield();
    } while(result == ESP_ERR_TIMEOUT);
    kct_unit_test_check(result == ESP_OK, __FILE__, __LINE__);
    wait_bytes(20);
    kct_unit_test_check(mock->output[16] == 0 && mock->output[17] == 0, __FILE__, __LINE__);
    kct_unit_test_check(kct_audio_devices_worker_shutdown(&worker) == ESP_OK && !worker, __FILE__, __LINE__);
    join_worker();
}

/// @brief Check capture ownership, stop ordering, wide samples, retries and bad driver counts.
static void test_capture_and_shutdown(void)
{
    kct_fixture *mock = fixture();
    mock->wide = true;
    mock->written = 0;
    mock->fail_close = true;
    kct_audio_devices_worker *worker = NULL;
    kct_unit_test_check(kct_audio_devices_worker_start(&worker) == ESP_OK, __FILE__, __LINE__);
    int32_t pcm = INT32_MAX;
    uint8_t *data = (uint8_t *)&pcm;
    kct_unit_test_check(kct_audio_devices_worker_submit_pcm(worker, data, 4) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_audio_devices_worker_stop(worker) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_audio_devices_worker_capture(worker, 8) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_audio_devices_worker_capture(worker, 8) == ESP_ERR_INVALID_STATE, __FILE__, __LINE__);
    size_t received;
    esp_err_t result;
    do
    {
        result = kct_audio_devices_worker_receive(worker, data, 2, &received);
        sched_yield();
    } while(result == ESP_ERR_NOT_FINISHED);
    kct_unit_test_check(result == ESP_ERR_INVALID_SIZE, __FILE__, __LINE__);
    kct_unit_test_check(kct_audio_devices_worker_receive(worker, data, 4, &received) == ESP_ERR_TIMEOUT,
        __FILE__, __LINE__);
    kct_unit_test_check(received == 4 && pcm == 0x5a5a5a5a, __FILE__, __LINE__);
    pcm = INT32_MIN;
    kct_unit_test_check(kct_audio_devices_worker_set_volume(worker, 50) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_audio_devices_worker_submit_pcm(worker, data, 4) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_audio_devices_worker_play(worker) == ESP_OK, __FILE__, __LINE__);
    wait_bytes(4);
    memcpy(&pcm, mock->output, 4);
    kct_unit_test_check(pcm == INT32_MIN / 2, __FILE__, __LINE__);
    mock->no_progress = true;
    kct_unit_test_check(kct_audio_devices_worker_submit_pcm(worker, data, 4) == ESP_OK, __FILE__, __LINE__);
    while((result = kct_audio_devices_worker_take_error(worker)) == ESP_OK)
    {
        sched_yield();
    }
    kct_unit_test_check(result == ESP_ERR_TIMEOUT, __FILE__, __LINE__);
    mock->bad_write = true;
    kct_unit_test_check(kct_audio_devices_worker_submit_pcm(worker, data, 4) == ESP_OK, __FILE__, __LINE__);
    while((result = kct_audio_devices_worker_take_error(worker)) == ESP_OK)
    {
        sched_yield();
    }
    kct_unit_test_check(result == ESP_ERR_INVALID_SIZE && kct_audio_devices_worker_take_error(worker) == ESP_OK,
        __FILE__, __LINE__);
    kct_unit_test_check(kct_audio_devices_worker_shutdown(&worker) == ESP_FAIL && worker, __FILE__, __LINE__);
    kct_unit_test_check(kct_audio_devices_worker_play(worker) == ESP_ERR_INVALID_STATE, __FILE__, __LINE__);
    kct_unit_test_check(kct_audio_devices_worker_shutdown(&worker) == ESP_OK && !worker, __FILE__, __LINE__);
    join_worker();
}

int main(void)
{
    kct_audio_devices_worker *worker = NULL;
    fixture()->fail_create = true;
    kct_unit_test_check(kct_audio_devices_worker_start(&worker) == ESP_ERR_NO_MEM && !worker, __FILE__, __LINE__);
    fixture()->fail_create = false;
    fixture()->fail_open = true;
    fixture()->fail_close = true;
    kct_unit_test_check(kct_audio_devices_worker_start(&worker) == ESP_ERR_NOT_SUPPORTED && worker, __FILE__, __LINE__);
    kct_unit_test_check(kct_audio_devices_worker_shutdown(&worker) == ESP_OK && !worker, __FILE__, __LINE__);
    join_worker();
    kct_unit_test_check(kct_audio_devices_worker_start(&worker) == ESP_ERR_NOT_SUPPORTED && !worker,
        __FILE__, __LINE__);
    join_worker();
    fixture()->fail_open = false;
    test_playback();
    test_capture_and_shutdown();
    return EXIT_SUCCESS;
}

// End of file.
