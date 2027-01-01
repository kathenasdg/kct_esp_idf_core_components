///
/// @file kct_audio_devices_worker.h
///
/// @brief Optional single-owner audio service for build-profile I2S devices.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

/// @brief Opaque worker owned by one application task. Do not copy or share the handle.
/// @details Enable KCT_AUDIO_ASYNC in CMake. Only the worker accesses the I2S device.
/// Use from task context only. Serialise all calls including startup and shutdown.
typedef struct kct_audio_devices_worker kct_audio_devices_worker;

enum
{
    KCT_AUDIO_PCM_BYTES = 2048,
    KCT_AUDIO_PCM_BUFFERS = 2,
    KCT_AUDIO_COMMAND_CAPACITY = 8
};

/// @brief Open the selected profile and wait for the worker to report startup.
/// @details Supply a pointer to a NULL handle. On error, a non-NULL handle means hardware cleanup
/// needs another attempt. Only shutdown is then permitted. Playback starts stopped at 100 percent.
/// All ordinary commands are nonblocking. ESP_OK means queued. ESP_ERR_TIMEOUT means retry later.
esp_err_t kct_audio_devices_worker_start(kct_audio_devices_worker **worker);

/// @brief Start playing submitted blocks in order. Playback stays armed until stop.
esp_err_t kct_audio_devices_worker_play(kct_audio_devices_worker *worker);

/// @brief Disarm playback and discard pending output. I2S data already in DMA can still play.
esp_err_t kct_audio_devices_worker_stop(kct_audio_devices_worker *worker);

/// @brief Set software output gain from 0 through 100 percent.
esp_err_t kct_audio_devices_worker_set_volume(kct_audio_devices_worker *worker, unsigned percent);

/// @brief Send silence instead of subsequent samples while muted. Preserve the selected gain.
esp_err_t kct_audio_devices_worker_set_mute(kct_audio_devices_worker *worker, bool muted);

/// @brief Copy one to KCT_AUDIO_PCM_BYTES bytes of whole native PCM frames into a free slot.
/// @details The caller can immediately reuse its memory. Blocks may be staged before play.
/// Both playback and capture use the same bounded pool. No free slot returns ESP_ERR_TIMEOUT.
esp_err_t kct_audio_devices_worker_submit_pcm(kct_audio_devices_worker *worker, const uint8_t *pcm, size_t bytes);

/// @brief Request one asynchronous read of whole frames. Collect the result before requesting another.
esp_err_t kct_audio_devices_worker_capture(kct_audio_devices_worker *worker, size_t bytes);

/// @brief Poll a capture. ESP_ERR_NOT_FINISHED means pending. An undersized destination keeps the result.
/// @details A completed read returns the driver status and copies any complete frames, even on timeout.
esp_err_t kct_audio_devices_worker_receive(kct_audio_devices_worker *worker, uint8_t *pcm, size_t capacity,
    size_t *received);

/// @brief Return and clear the first unreported playback transfer error.
esp_err_t kct_audio_devices_worker_take_error(kct_audio_devices_worker *worker);

/// @brief Wait for worker-owned teardown and discard outstanding buffers. An empty handle is safe.
/// @details Success clears the handle. On failure retain the handle and retry shutdown from the same task.
esp_err_t kct_audio_devices_worker_shutdown(kct_audio_devices_worker **worker);

// End of file.
