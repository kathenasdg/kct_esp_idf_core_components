///
/// @file kct_unit_test_build_profiles.c
///
/// @brief Link-only substitutes for the generated board profile objects.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_device_configuration_display_controller_boards_build_config.h"
#include "kct_device_configuration_mcu_based_development_devices.h"

// The validation tests supply their own explicit profiles, not these placeholders.
const kct_device_configuration_display_with_mcu_devices_build_configuration
    kct_device_configuration_display_with_mcu_devices_build_config = {0};
const kct_device_configuration_mcu_development_devices_build_configuration
    kct_device_configuration_mcu_development_devices_build_config = {0};

// End of file.
