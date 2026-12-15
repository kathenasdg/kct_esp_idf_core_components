#
# File: CMakeLists.txt
#
# Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
#
# License: GPL-3.0-or-later
#

idf_component_register(
    SRCS
        "src/kct_touch_display_controller.c"
    INCLUDE_DIRS
        "include"
    REQUIRES
        esp_common
        kct_device_configuration
        kct_esp_microcontrollers
        kct_display_with_mcu_devices
        kct_touch_controllers
        esp_driver_gpio
        esp_driver_i2c
)

target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu17 -Wall -Wextra -Werror)
include("${CMAKE_CURRENT_LIST_DIR}/../cmake/kct_build_configuration.cmake")
kct_apply_build_profile(${COMPONENT_LIB})

# End of file.
