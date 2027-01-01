# Asynchronous I2S audio

Enable `KCT_AUDIO_ASYNC` before ESP-IDF configures the components. It defaults to OFF and the synchronous API
remains available. For example, use `idf.py -D KCT_AUDIO_ASYNC=ON build`. Include `kct_audio_devices_worker.h`
and require `kct_audio_devices` in the application component.

## Ownership

One application task owns a handle initially set to NULL. Only the worker opens, transfers and closes its I2S
device. Never open the same port with the synchronous API at the same time. Replace any existing driver owner
before enabling this workflow. The worker uses the selected board profile and its pin checks. External codec
register setup remains separate, as with the synchronous build-profile API.

Start and shutdown wait for the owner task. Keep them outside the frame loop. All other calls return without
waiting for I2S or queue space. One handle must not be used concurrently by different tasks or from interrupts.
If several game systems produce sounds, have the application owner order their requests.

## Playing sound

This helper queues the first block on a stopped worker. Call start once during setup, check the result and
retain the handle until shutdown. Prepare signed PCM with the sample rate, channels and bit depth in the YAML.
For Guition this is 44,100 Hz with interleaved 16-bit stereo frames.

```c
static esp_err_t start_sound(kct_audio_devices_worker *worker, const int16_t *stereo, size_t frames)
{
    if(frames == 0u || frames > KCT_AUDIO_PCM_BYTES / (2u * sizeof(*stereo)))
    {
        return ESP_ERR_INVALID_SIZE;
    }
    esp_err_t result = kct_audio_devices_worker_submit_pcm(worker, (const uint8_t *)stereo,
        frames * 2u * sizeof(*stereo));
    return result == ESP_OK ? kct_audio_devices_worker_play(worker) : result;
}
```

A successful submission copies the block. The source may immediately be changed or released. If submission returns
`ESP_ERR_TIMEOUT`, keep that block and try later. If only play failed because the queue filled, retry only play.
A successful play arms subsequent blocks until stop. Submit additional blocks in order. Do not busy-wait in LVGL.
At the Guition sample format each full block represents about 11.6 ms. Feed the pool often enough to avoid gaps.

- `kct_audio_devices_worker_set_volume` accepts 0–100 percent. Gain starts at 100 percent.
- `kct_audio_devices_worker_set_mute` consumes the stream silently while retaining its volume.
- `kct_audio_devices_worker_stop` discards pending playback blocks and disarms playback. New blocks can be staged.
- `kct_audio_devices_worker_take_error` retrieves and clears the first pending playback error. A partial transfer
  with valid progress continues at the next complete frame. A stalled or malformed transfer drops that block.

Control changes take effect at command boundaries between I2S calls. Already queued hardware DMA audio may still
sound. Shutdown discards pending audio and is not a playback completion fence.

## Capture and shutdown

On boards with microphone input, request a block with `kct_audio_devices_worker_capture`. Poll
`kct_audio_devices_worker_receive` with a destination and byte-count output. Only one capture can be outstanding.
An unfinished request returns `ESP_ERR_NOT_FINISHED`. An undersized destination leaves the result available.
Inspect the byte count even if the driver timed out. Capture and playback share two slots and one serial I/O loop.
A pending read can delay playback. This interface does not guarantee uninterrupted full-duplex streaming.

Use `kct_audio_devices_worker_shutdown(&worker)` at teardown, including after a failed start that left a handle.
Success clears the handle. If cleanup fails, keep the handle and retry shutdown. Do not delete the task externally.

## Resource budget

The worker allocates a 4,096-byte stack, two 2,048-byte PCM blocks and an eight-command queue, plus task and
device bookkeeping and the existing I2S DMA buffers. There is no per-command heap allocation. Priority is 6.
`KCT_AUDIO_TASK_CORE` defaults to -1 (unpinned). Select 0 or 1 to keep hardware setup and teardown on one
specific core where required. Unavailable cores fall back to no affinity. Each I2S call requests a 20 ms timeout.
