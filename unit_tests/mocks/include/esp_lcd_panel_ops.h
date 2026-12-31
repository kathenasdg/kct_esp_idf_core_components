///
/// @file esp_lcd_panel_ops.h
///
/// @brief Host-only LCD panel handle type.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

// Test fixture only. Do not include this header in firmware builds.

#pragma once

#include <stdint.h>
#include "esp_err.h"

typedef struct kct_mock_lcd_panel *esp_lcd_panel_handle_t;

esp_err_t esp_lcd_panel_draw_bitmap(esp_lcd_panel_handle_t panel, int x, int y, int end_x, int end_y,
    const uint16_t *pixels);

// End of file.
