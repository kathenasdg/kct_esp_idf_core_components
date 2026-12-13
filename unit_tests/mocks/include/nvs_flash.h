///
/// @file nvs_flash.h
///
/// @brief Host-only NVS flash initialisation interface.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

// Test fixture only. Do not include this header in firmware builds.

#pragma once

#include "esp_err.h"

esp_err_t nvs_flash_init(void);

// End of file.
