///
/// @file task.h
///
/// @brief Host-only task delay interface.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

// Test fixture only. Do not include this header in firmware builds.

#pragma once

#include "freertos/FreeRTOS.h"

void vTaskDelay(TickType_t ticks);

// End of file.
