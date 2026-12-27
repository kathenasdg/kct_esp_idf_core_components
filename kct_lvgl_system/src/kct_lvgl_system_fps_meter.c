///
/// @file kct_lvgl_system_fps_meter.c
///
/// @brief Measure actual rendered refresh throughput over elapsed wall-clock time.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_lvgl_system_fps_meter.h"

#include <stddef.h>

static const int64_t kct_lvgl_system_fps_meter_sample_interval_microseconds = 1000000;

static void kct_lvgl_system_fps_meter_reset_window(kct_lvgl_system_fps_meter *meter, int64_t now_microseconds)
{
    meter->window_started_microseconds = now_microseconds;
    meter->last_microseconds = now_microseconds;
    meter->window_frames = 0u;
    meter->pending_frames = 0u;
    meter->rendered_in_refresh = false;
    meter->initialized = now_microseconds >= 0;
}

void kct_lvgl_system_fps_meter_begin(kct_lvgl_system_fps_meter *meter, int64_t now_microseconds)
{
    if(meter == NULL)
    {
        return;
    }

    if(!meter->initialized || now_microseconds < meter->last_microseconds)
    {
        kct_lvgl_system_fps_meter_reset_window(meter, now_microseconds);
    }

    meter->last_microseconds = now_microseconds;
    meter->rendered_in_refresh = false;
    meter->pending_frames = 0u;
}

void kct_lvgl_system_fps_meter_refresh_started(kct_lvgl_system_fps_meter *meter)
{
    if(meter != NULL)
        meter->rendered_in_refresh = false;
}

void kct_lvgl_system_fps_meter_render_started(kct_lvgl_system_fps_meter *meter)
{
    if(meter != NULL)
        meter->rendered_in_refresh = true;
}

void kct_lvgl_system_fps_meter_refresh_finished(kct_lvgl_system_fps_meter *meter)
{
    if(meter != NULL && meter->rendered_in_refresh)
    {
        if(meter->pending_frames < UINT32_MAX)
            ++meter->pending_frames;
        meter->rendered_in_refresh = false;
    }
}

bool kct_lvgl_system_fps_meter_finish(kct_lvgl_system_fps_meter *meter, int64_t now_microseconds)
{
    if(meter == NULL)
    {
        return false;
    }

    if(!meter->initialized || now_microseconds < meter->last_microseconds)
    {
        kct_lvgl_system_fps_meter_reset_window(meter, now_microseconds);

        return false;
    }
    meter->last_microseconds = now_microseconds;

    // Commit rendered refreshes only after the caller has collected the final flush.
    uint64_t frames = (uint64_t)meter->window_frames + meter->pending_frames;
    meter->window_frames = frames > UINT32_MAX ? UINT32_MAX : (uint32_t)frames;
    meter->pending_frames = 0u;

    uint64_t elapsed = (uint64_t)(now_microseconds - meter->window_started_microseconds);
    if(elapsed < (uint64_t)kct_lvgl_system_fps_meter_sample_interval_microseconds)
    {
        return false;
    }

    // Divide by the actual elapsed time, including sleep and scheduler delays.
    uint64_t scaled = (uint64_t)meter->window_frames * 1000000u;
    uint64_t rounded = scaled / elapsed + (scaled % elapsed >= (elapsed + 1u) / 2u);
    uint32_t reading = (uint32_t)rounded;
    bool changed = !meter->has_sample || reading != meter->frames_per_second;
    meter->frames_per_second = reading;
    meter->has_sample = true;
    meter->window_started_microseconds = now_microseconds;
    meter->window_frames = 0u;

    return changed;
}

// End of file.
