///
/// @file kct_device_configuration_board_model.h
///
/// @brief Board identifiers shared by firmware and the host generator.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include <stddef.h>

/// @brief Identifies one of the supported controller-board profiles.
typedef enum
{
    /// @brief Represents controller board model espduino s3.
    KCT_MCU_DEVELOPMENT_DEVICES_MODEL_ESPDUINO_S3 = 0,
    /// @brief Represents controller board model keyestudio esp32 s3 pro.
    KCT_MCU_DEVELOPMENT_DEVICES_MODEL_KEYESTUDIO_ESP32_S3_PRO,
    KCT_MCU_DEVELOPMENT_DEVICES_MODEL_GENERIC,
    /// @brief Integrated GUITION JC4827W543C controller board.
    KCT_MCU_DEVELOPMENT_DEVICES_MODEL_GUITION_JC4827W543C,
    /// @brief Integrated Waveshare 4B controller board.
    KCT_MCU_DEVELOPMENT_DEVICES_MODEL_WAVESHARE_ESP32_S3_TOUCH_LCD_4B
} kct_mcu_development_devices_model;

/// @brief Return the YAML identifier for a board model or NULL for an unknown value.
static inline const char *kct_device_configuration_board_id(kct_mcu_development_devices_model model)
{
    switch(model)
    {
        case KCT_MCU_DEVELOPMENT_DEVICES_MODEL_ESPDUINO_S3:
            return "espduino_s3";
        case KCT_MCU_DEVELOPMENT_DEVICES_MODEL_KEYESTUDIO_ESP32_S3_PRO:
            return "keyestudio_esp32_s3_pro";
        case KCT_MCU_DEVELOPMENT_DEVICES_MODEL_GENERIC:
            return "generic";
        case KCT_MCU_DEVELOPMENT_DEVICES_MODEL_GUITION_JC4827W543C:
            return "guition_jc4827w543c";
        case KCT_MCU_DEVELOPMENT_DEVICES_MODEL_WAVESHARE_ESP32_S3_TOUCH_LCD_4B:
            return "waveshare_esp32_s3_touch_lcd_4b";
        default:
            return NULL;
    }
}

// End of file.
