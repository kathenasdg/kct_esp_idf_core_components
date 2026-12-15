///
/// @file kct_lvgl_system_fps_meter.h
///
/// @brief Measure completed rendered frames per second.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include <stdbool.h>
#include <stdint.h>

/// @brief Caller-owned meter, used only by the LVGL owner task.
typedef struct
{
    int64_t window_started_microseconds;
    int64_t last_microseconds;
    uint32_t window_frames;
    uint32_t pending_frames;
    uint32_t frames_per_second;
    bool rendered_in_refresh;
    bool initialized;
    bool has_sample;
} kct_lvgl_system_fps_meter;

/// @brief Begin a processing tick, before calling LVGL; retain the FPS sampling window.
void kct_lvgl_system_fps_meter_begin(kct_lvgl_system_fps_meter *meter, int64_t now_microseconds);

/// @brief Start a refresh cycle; empty refreshes do not count.
void kct_lvgl_system_fps_meter_refresh_started(kct_lvgl_system_fps_meter *meter);

/// @brief Note that LVGL drew at least one area in the refresh.
void kct_lvgl_system_fps_meter_render_started(kct_lvgl_system_fps_meter *meter);

/// @brief Note a completed LVGL refresh event (DMA may still be outstanding).
void kct_lvgl_system_fps_meter_refresh_finished(kct_lvgl_system_fps_meter *meter);

/// @brief Sample after successful final flush completion, before sleeping.
/// @return True for the first sample or when a subsequent one-second-or-longer
/// window produces a changed whole-FPS reading.
bool kct_lvgl_system_fps_meter_finish(kct_lvgl_system_fps_meter *meter, int64_t now_microseconds);

// End of file.
