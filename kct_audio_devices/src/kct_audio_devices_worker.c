///
/// @file kct_audio_devices_worker.c
///
/// @brief Queue copied PCM and control commands to one I2S owner.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "kct_task_configuration.h"
#include "kct_audio_devices.h"
#include "kct_audio_devices_worker.h"

enum
{
    KCT_AUDIO_STACK_BYTES = 4096,
    KCT_AUDIO_PRIORITY = 6,
    KCT_AUDIO_TIMEOUT_MS = 20,
    KCT_AUDIO_SLICE_BYTES = 256
};

typedef enum
{
    KCT_AUDIO_PLAY,
    KCT_AUDIO_STOP,
    KCT_AUDIO_VOLUME,
    KCT_AUDIO_MUTE,
    KCT_AUDIO_SUBMIT,
    KCT_AUDIO_CAPTURE,
    KCT_AUDIO_SHUTDOWN
} kct_audio_operation;

typedef struct
{
    atomic_bool busy;
    size_t bytes;
    uint8_t pcm[KCT_AUDIO_PCM_BYTES];
} kct_audio_block;

typedef struct
{
    kct_audio_operation operation;
    unsigned value;
    kct_audio_block *block;
} kct_audio_command;

struct kct_audio_devices_worker
{
    QueueHandle_t commands;
    kct_audio_devices device;
    kct_audio_block blocks[KCT_AUDIO_PCM_BUFFERS];
    size_t frame_bytes;
    atomic_int error;

    // Only the client changes the capture pointer. The worker publishes the result after the read.
    kct_audio_block *capture;
    atomic_bool captured;
    esp_err_t read_result;

    // Startup and shutdown are synchronous barriers. Only the client changes closing.
    atomic_bool acknowledged;
    esp_err_t result;
    bool released;
    bool closing;

    // Playback state belongs exclusively to the worker.
    kct_audio_block *pending[KCT_AUDIO_PCM_BUFFERS];
    size_t count;
    size_t offset;
    unsigned volume;
    bool playing;
    bool muted;
};

/// @brief Return the head block to the client only after the last driver access.
static void kct_audio_release_head(kct_audio_devices_worker *worker)
{
    atomic_store(&worker->pending[0]->busy, false);
    --worker->count;
    memmove(worker->pending, worker->pending + 1, worker->count * sizeof(worker->pending[0]));
    worker->offset = 0u;
}

/// @brief Scale signed samples without modifying the original block on short writes.
static void kct_audio_scale(uint8_t *output, const uint8_t *input, size_t bytes, size_t width, int gain)
{
    for(size_t i = 0; i < bytes; i += width)
    {
        if(width == sizeof(int16_t))
        {
            int16_t sample;
            memcpy(&sample, input + i, sizeof(sample));
            sample = (int16_t)((int32_t)sample * gain / 100);
            memcpy(output + i, &sample, sizeof(sample));
        }
        else
        {
            int32_t sample;
            memcpy(&sample, input + i, sizeof(sample));
            sample = (int32_t)((int64_t)sample * gain / 100);
            memcpy(output + i, &sample, sizeof(sample));
        }
    }
}

/// @brief Send one bounded slice, then check for control commands before continuing.
static void kct_audio_output(kct_audio_devices_worker *worker)
{
    kct_audio_block *block = worker->pending[0];
    const uint8_t *data = block->pcm + worker->offset;
    uint8_t scaled[KCT_AUDIO_SLICE_BYTES];
    size_t bytes = block->bytes - worker->offset;
    if(bytes > sizeof(scaled))
    {
        bytes = sizeof(scaled);
    }

    if(worker->muted || worker->volume == 0u)
    {
        memset(scaled, 0, bytes);
        data = scaled;
    }
    else if(worker->volume != 100u)
    {
        kct_audio_scale(scaled, data, bytes, worker->device.configuration.bits_per_sample / 8u, (int)worker->volume);
        data = scaled;
    }

    size_t written = 0u;
    esp_err_t result = kct_audio_devices_write(&worker->device, data, bytes, &written, KCT_AUDIO_TIMEOUT_MS);
    if(written > bytes || written % worker->frame_bytes != 0u)
    {
        result = ESP_ERR_INVALID_SIZE;
    }
    else if(written != 0u && (result == ESP_OK || result == ESP_ERR_TIMEOUT))
    {
        worker->offset += written;
        if(worker->offset == block->bytes)
        {
            kct_audio_release_head(worker);
        }
        return;
    }

    // A failed or stalled block cannot monopolise the owner. Leave later commands serviceable.
    int previous = ESP_OK;
    atomic_compare_exchange_strong(&worker->error, &previous, result == ESP_OK ? ESP_ERR_TIMEOUT : result);
    kct_audio_release_head(worker);
}

/// @brief Process a queued command. A successful shutdown ends all access to worker memory.
static bool kct_audio_dispatch(kct_audio_devices_worker *worker, kct_audio_command command)
{
    switch(command.operation)
    {
        case KCT_AUDIO_PLAY:
            worker->playing = true;
            break;
        case KCT_AUDIO_STOP:
            worker->playing = false;
            while(worker->count != 0u)
            {
                kct_audio_release_head(worker);
            }
            break;
        case KCT_AUDIO_VOLUME:
            worker->volume = command.value;
            break;
        case KCT_AUDIO_MUTE:
            worker->muted = command.value != 0u;
            break;
        case KCT_AUDIO_SUBMIT:
            // Each queued or pending block holds a unique reservation from the same pool.
            worker->pending[worker->count++] = command.block;
            break;
        case KCT_AUDIO_CAPTURE:
        {
            size_t received = 0u;
            worker->read_result = kct_audio_devices_read(&worker->device, command.block->pcm,
                command.block->bytes, &received, KCT_AUDIO_TIMEOUT_MS);
            if(received > command.block->bytes || received % worker->frame_bytes != 0u)
            {
                worker->read_result = ESP_ERR_INVALID_SIZE;
                received = 0u;
            }
            command.block->bytes = received;
            atomic_store(&worker->captured, true);
            break;
        }
        case KCT_AUDIO_SHUTDOWN:
            worker->playing = false;
            worker->result = kct_audio_devices_deinitialize(&worker->device);
            return worker->result == ESP_OK;
    }
    return false;
}

/// @brief FreeRTOS task entry. Publish completion only after all device and queue accesses finish.
static void kct_audio_worker_task(void *argument)
{
    kct_audio_devices_worker *worker = argument;
    worker->result = kct_audio_devices_initialize_from_build_profile(&worker->device);
    if(worker->result != ESP_OK)
    {
        worker->released = kct_audio_devices_deinitialize(&worker->device) == ESP_OK;
        if(worker->released)
        {
            atomic_store(&worker->acknowledged, true);
            vTaskDelete(NULL);
            return;
        }
    }
    else
    {
        worker->frame_bytes = worker->device.configuration.channels *
            (worker->device.configuration.bits_per_sample / 8u);
        worker->volume = 100u;
    }
    atomic_store(&worker->acknowledged, true);

    for(;;)
    {
        kct_audio_command command;
        // Limit command draining so a continuous stream of gain changes cannot starve output.
        for(unsigned i = 0; i < KCT_AUDIO_COMMAND_CAPACITY; ++i)
        {
            TickType_t wait = worker->playing && worker->count != 0u ? 0u : portMAX_DELAY;
            if(xQueueReceive(worker->commands, &command, wait) != pdTRUE)
            {
                break;
            }
            bool done = kct_audio_dispatch(worker, command);
            if(command.operation == KCT_AUDIO_SHUTDOWN)
            {
                worker->released = done;
                atomic_store(&worker->acknowledged, true);
                if(done)
                {
                    vTaskDelete(NULL);
                    return;
                }
            }
        }
        if(worker->playing && worker->count != 0u)
        {
            kct_audio_output(worker);
        }
    }
}

/// @brief Only lifecycle calls wait for the device owner. No client task notification slot is required.
static esp_err_t kct_audio_wait(kct_audio_devices_worker **handle)
{
    kct_audio_devices_worker *worker = *handle;
    while(!atomic_load(&worker->acknowledged))
    {
        vTaskDelay(1u);
    }

    esp_err_t result = worker->result;
    if(worker->released)
    {
        vQueueDelete(worker->commands);
        free(worker);
        *handle = NULL;
    }
    else if(result != ESP_OK)
    {
        worker->closing = true;
    }
    return result;
}

/// @brief Reserve the queue and PCM pool before creating the device owner.
esp_err_t kct_audio_devices_worker_start(kct_audio_devices_worker **handle)
{
    if(handle == NULL || *handle != NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }
    kct_audio_devices_worker *worker = calloc(1u, sizeof(*worker));
    if(worker == NULL)
    {
        return ESP_ERR_NO_MEM;
    }
    atomic_init(&worker->acknowledged, false);
    atomic_init(&worker->captured, false);
    atomic_init(&worker->error, ESP_OK);
    for(size_t i = 0; i < KCT_AUDIO_PCM_BUFFERS; ++i)
    {
        atomic_init(&worker->blocks[i].busy, false);
    }
    worker->commands = xQueueCreate(KCT_AUDIO_COMMAND_CAPACITY, sizeof(kct_audio_command));
    if(worker->commands == NULL)
    {
        free(worker);
        return ESP_ERR_NO_MEM;
    }
    if(xTaskCreatePinnedToCore(kct_audio_worker_task, "kct_audio", KCT_AUDIO_STACK_BYTES, worker,
            KCT_AUDIO_PRIORITY, NULL, kct_task_configuration_resolve_core(KCT_AUDIO_TASK_CORE)) != pdPASS)
    {
        vQueueDelete(worker->commands);
        free(worker);
        return ESP_ERR_NO_MEM;
    }
    *handle = worker;
    return kct_audio_wait(handle);
}

/// @brief Enqueue teardown even when the command queue was full. Retain the owner for cleanup retries.
esp_err_t kct_audio_devices_worker_shutdown(kct_audio_devices_worker **handle)
{
    if(handle == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }
    kct_audio_devices_worker *worker = *handle;
    if(worker == NULL)
    {
        return ESP_OK;
    }
    worker->closing = true;
    atomic_store(&worker->acknowledged, false);
    const kct_audio_command command = {.operation = KCT_AUDIO_SHUTDOWN};
    if(xQueueSend(worker->commands, &command, portMAX_DELAY) != pdTRUE)
    {
        return ESP_ERR_TIMEOUT;
    }
    return kct_audio_wait(handle);
}

/// @brief Reject playback on input-only devices. No ordinary submission waits for queue space.
static esp_err_t kct_audio_enqueue(kct_audio_devices_worker *worker, kct_audio_operation operation,
    unsigned value, kct_audio_block *block)
{
    if(worker == NULL || worker->closing)
    {
        return ESP_ERR_INVALID_STATE;
    }
    if(operation == KCT_AUDIO_CAPTURE ? !worker->device.configuration.input_enabled :
        !worker->device.configuration.output_enabled)
    {
        return ESP_ERR_NOT_SUPPORTED;
    }
    const kct_audio_command command = {.operation = operation, .value = value, .block = block};
    return xQueueSend(worker->commands, &command, 0u) == pdTRUE ? ESP_OK : ESP_ERR_TIMEOUT;
}

/// @brief Arm playback.
esp_err_t kct_audio_devices_worker_play(kct_audio_devices_worker *worker)
{
    return kct_audio_enqueue(worker, KCT_AUDIO_PLAY, 0u, NULL);
}

/// @brief Discard pending playback at the next command boundary.
esp_err_t kct_audio_devices_worker_stop(kct_audio_devices_worker *worker)
{
    return kct_audio_enqueue(worker, KCT_AUDIO_STOP, 0u, NULL);
}

/// @brief Select a linear software gain.
esp_err_t kct_audio_devices_worker_set_volume(kct_audio_devices_worker *worker, unsigned percent)
{
    return percent <= 100u ? kct_audio_enqueue(worker, KCT_AUDIO_VOLUME, percent, NULL) : ESP_ERR_INVALID_ARG;
}

/// @brief Change the mute state without overwriting the gain.
esp_err_t kct_audio_devices_worker_set_mute(kct_audio_devices_worker *worker, bool muted)
{
    return kct_audio_enqueue(worker, KCT_AUDIO_MUTE, muted, NULL);
}

/// @brief Reserve one block through completion or roll the reservation back on enqueue failure.
static esp_err_t kct_audio_submit(kct_audio_devices_worker *worker, const uint8_t *pcm, size_t bytes)
{
    if(worker == NULL || worker->closing)
    {
        return ESP_ERR_INVALID_STATE;
    }
    if(bytes == 0u || bytes > KCT_AUDIO_PCM_BYTES || worker->frame_bytes == 0u || bytes % worker->frame_bytes != 0u)
    {
        return ESP_ERR_INVALID_SIZE;
    }
    if(pcm == NULL && worker->capture != NULL)
    {
        return ESP_ERR_INVALID_STATE;
    }
    for(size_t i = 0; i < KCT_AUDIO_PCM_BUFFERS; ++i)
    {
        kct_audio_block *block = &worker->blocks[i];
        if(atomic_exchange(&block->busy, true))
        {
            continue;
        }
        block->bytes = bytes;
        if(pcm != NULL)
        {
            memcpy(block->pcm, pcm, bytes);
        }
        esp_err_t result = kct_audio_enqueue(worker, pcm == NULL ? KCT_AUDIO_CAPTURE : KCT_AUDIO_SUBMIT, 0u, block);
        if(result != ESP_OK)
        {
            atomic_store(&block->busy, false);
        }
        else if(pcm == NULL)
        {
            worker->capture = block;
        }
        return result;
    }
    return ESP_ERR_TIMEOUT;
}

/// @brief Copy submitted playback frames before the caller regains control.
esp_err_t kct_audio_devices_worker_submit_pcm(kct_audio_devices_worker *worker, const uint8_t *pcm, size_t bytes)
{
    return pcm == NULL ? ESP_ERR_INVALID_ARG : kct_audio_submit(worker, pcm, bytes);
}

/// @brief Reserve a worker-owned destination for one microphone read.
esp_err_t kct_audio_devices_worker_capture(kct_audio_devices_worker *worker, size_t bytes)
{
    return kct_audio_submit(worker, NULL, bytes);
}

/// @brief Copy completed input before returning its slot to the shared pool.
esp_err_t kct_audio_devices_worker_receive(kct_audio_devices_worker *worker, uint8_t *pcm, size_t capacity,
    size_t *received)
{
    if(pcm == NULL || received == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }
    *received = 0u;
    if(worker == NULL || worker->closing || worker->capture == NULL)
    {
        return ESP_ERR_INVALID_STATE;
    }
    if(!atomic_load(&worker->captured))
    {
        return ESP_ERR_NOT_FINISHED;
    }
    if(capacity < worker->capture->bytes)
    {
        return ESP_ERR_INVALID_SIZE;
    }
    *received = worker->capture->bytes;
    memcpy(pcm, worker->capture->pcm, *received);
    atomic_store(&worker->captured, false);
    atomic_store(&worker->capture->busy, false);
    worker->capture = NULL;
    return worker->read_result;
}

/// @brief Consume a pending playback error.
esp_err_t kct_audio_devices_worker_take_error(kct_audio_devices_worker *worker)
{
    return worker == NULL ? ESP_ERR_INVALID_ARG : atomic_exchange(&worker->error, ESP_OK);
}

// End of file.
