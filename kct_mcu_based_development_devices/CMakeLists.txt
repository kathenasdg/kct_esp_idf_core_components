#
# File: CMakeLists.txt
#
# Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
#
# License: GPL-3.0-or-later
#

# Component: kct_mcu_based_development_devices
# Runtime MCU board mapping; YAML generation is owned by kct_device_configuration.

idf_component_register(
    SRCS
        "src/kct_mcu_based_development_devices.c"
        "src/kct_mcu_based_development_devices_esp_now.c"
        "src/kct_mcu_based_development_devices_wireless.c"
    INCLUDE_DIRS
        "include"
    REQUIRES
        esp_common
        esp_driver_gpio
        kct_esp_microcontrollers
        kct_device_configuration
)

target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu17 -Wall -Wextra -Werror)
include("${CMAKE_CURRENT_LIST_DIR}/../cmake/kct_build_configuration.cmake")
kct_apply_build_profile(${COMPONENT_LIB})

# End of file.
