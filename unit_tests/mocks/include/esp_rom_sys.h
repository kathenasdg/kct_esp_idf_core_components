///
/// @file esp_rom_sys.h
///
/// @brief Host-only ROM delay interface.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

// Test fixture only. Do not include this header in firmware builds.

#pragma once

#include <stdint.h>

void esp_rom_delay_us(uint32_t microseconds);

// End of file.
