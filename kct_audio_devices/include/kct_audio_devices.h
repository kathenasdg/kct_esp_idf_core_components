///
/// @file kct_audio_devices.h
///
/// @brief Audio playback and recording over standard I2S for KCT display boards.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"

#include "driver/i2s_std.h"
#include "esp_err.h"

#include "kct_device_configuration_display_with_mcu_devices.h"

/// @brief An audio device and the I2S channels it currently owns.
/// @details Initialise this structure to zero before its first use. I2S channels and an optional
/// amplifier-enable GPIO belong to this component; display and touch drivers remain independent.
/// Calls on one object must be serialised by the application; the object is not thread-safe.
typedef struct
{
    /// @brief Output channel, or NULL if no output was configured.
    i2s_chan_handle_t transmit_channel;
    /// @brief Input channel, or NULL if no input was configured.
    i2s_chan_handle_t receive_channel;
    /// @brief A copy of the selected read-only device profile.
    kct_device_configuration_audio_configuration configuration;
    /// @brief True after both required channels have started successfully.
    bool initialized;
    /// @brief Track enabled channels so they can be released if setup fails.
    bool transmit_enabled;
    bool receive_enabled;
    /// @brief True if this component set up the amplifier-enable pin.
    bool amplifier_gpio_owned;
} kct_audio_devices;

/// @brief Start standard (Philips) I2S PCM using the supplied pin configuration.
/// @details A profile must declare input and/or output, a sample rate, sample width, channel count
/// and non-overlapping pins. 16- and 32-bit signed PCM is supported, with mono or interleaved
/// stereo samples. Audio samples are passed without resampling, decoding, mixing or volume
/// adjustment. This component is an I2S master, not a slave; external codecs must accept the
/// standard I2S protocol. If a codec requires I2C register programming, callers must set that up
/// separately before attempting playback. A mono amplifier fed from a stereo bus may select only
/// one side; duplicate mono samples into both channels where the board needs it.
/// @param audio_device Caller-owned, zero-initialised audio device object.
/// @param configuration I2S wiring and sample format to copy into the audio device.
/// @return ESP_OK on success or the original ESP-IDF setup error. On setup failure the
/// function attempts to release acquired channels and GPIO. If cleanup also fails,
/// ownership is retained in the audio device; retry kct_audio_devices_deinitialize() before reuse.
esp_err_t kct_audio_devices_initialize(kct_audio_devices *audio_device,
    const kct_device_configuration_audio_configuration *configuration);

/// @brief Start audio using the selected display-board YAML audio section.
/// @details Performs the active display/touch/audio GPIO conflict check before allocating channels;
/// SD and USB GPIOs are optional and are not activated. Boards with no declared I2S wiring return
/// ESP_ERR_NOT_SUPPORTED.
/// @param audio_device Caller-owned, zero-initialised object.
esp_err_t kct_audio_devices_initialize_from_build_profile(kct_audio_devices *audio_device);

/// @brief Write complete signed PCM frames to the configured output.
/// @details Buffer bytes must contain complete mono or interleaved stereo frames in the configured
/// 16- or 32-bit native little-endian sample width. A timeout may return fewer bytes than requested;
/// inspect bytes_written. A timeout_milliseconds of UINT32_MAX means wait indefinitely.
/// @param audio_device A running audio device with output enabled.
/// @param pcm_bytes Caller-owned PCM buffer; retained only during this call.
/// @param size_bytes Size in bytes, divisible by the audio frame size.
/// @param bytes_written Receives transferred byte count, including on errors.
/// @param timeout_milliseconds Maximum wait in milliseconds (UINT32_MAX for indefinite).
esp_err_t kct_audio_devices_write(kct_audio_devices *audio_device, const uint8_t *pcm_bytes,
    size_t size_bytes, size_t *bytes_written, uint32_t timeout_milliseconds);

/// @brief Read complete signed PCM frames from a configured I2S microphone.
/// @details The device profile must explicitly enable input. This is raw PCM; ADC/microphone
/// formats other than standard I2S require another driver. Read byte counts may be shorter than
/// requested after a timeout.
/// @param audio_device A running audio device with input enabled.
/// @param pcm_bytes Writable, caller-owned destination for captured PCM.
/// @param size_bytes Capacity in bytes, divisible by the audio frame size.
/// @param bytes_read Receives transferred byte count, including on errors.
/// @param timeout_milliseconds Maximum wait in milliseconds (UINT32_MAX for indefinite).
esp_err_t kct_audio_devices_read(kct_audio_devices *audio_device, uint8_t *pcm_bytes,
    size_t size_bytes, size_t *bytes_read, uint32_t timeout_milliseconds);

/// @brief Stop both channels and release all resources held by the audio device.
/// @details Safe for a zero-initialised or already deinitialised object. Amplifier-enable is driven
/// inactive before its GPIO is released; it is never forced on during error cleanup. The first
/// cleanup error is returned. Streaming is disabled even on failure. Retained handles and
/// ownership flags allow the caller to retry deinitialisation.
esp_err_t kct_audio_devices_deinitialize(kct_audio_devices *audio_device);

// End of file.
