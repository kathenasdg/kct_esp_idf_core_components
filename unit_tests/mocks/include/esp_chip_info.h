///
/// @file esp_chip_info.h
///
/// @brief Host-only chip model type.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

// Test fixture only. Do not include this header in firmware builds.

#pragma once

typedef int esp_chip_model_t;

enum { CHIP_FEATURE_WIFI_BGN = 1, CHIP_FEATURE_BLE = 2, CHIP_FEATURE_BT = 4 };

typedef struct
{
    unsigned features;
} esp_chip_info_t;

void esp_chip_info(esp_chip_info_t *chip);

// End of file.
