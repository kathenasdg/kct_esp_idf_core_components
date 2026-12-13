///
/// @file kct_display_with_mcu_devices_nv3041a.h
///
/// @brief Private NV3041A controller operations.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include "kct_display_with_mcu_devices.h"

/// @brief Reject bus or rotation combinations unsupported by NV3041A.
esp_err_t kct_display_with_mcu_devices_nv3041a_validate_configuration(
    const kct_display_with_mcu_devices_configuration *configuration);

/// @brief Send the supplied or built-in NV3041A panel startup commands.
esp_err_t kct_display_with_mcu_devices_nv3041a_initialize(kct_display_with_mcu_devices *display);

/// @brief Set the NV3041A memory access direction for supported rotations.
esp_err_t kct_display_with_mcu_devices_nv3041a_set_rotation(kct_display_with_mcu_devices *display,
    kct_display_with_mcu_devices_rotation rotation);

// End of file.
