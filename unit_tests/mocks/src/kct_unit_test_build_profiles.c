///
/// @file kct_unit_test_build_profiles.c
///
/// @brief Link-only substitutes for the generated board profile objects.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_device_configuration_display_with_mcu_devices_build_config.h"
#include "kct_device_configuration_mcu_development_devices.h"

const kct_device_configuration_display_with_mcu_devices_build_configuration *
kct_device_configuration_get_display_with_mcu_devices_build_profile(void)
{
    static const kct_device_configuration_display_with_mcu_devices_build_configuration profile = {0};
    return &profile;
}

const kct_device_configuration_mcu_development_devices_build_configuration *
kct_device_configuration_get_mcu_development_devices_build_profile(void)
{
    static const kct_device_configuration_mcu_development_devices_build_configuration profile = {0};
    return &profile;
}

// End of file.
