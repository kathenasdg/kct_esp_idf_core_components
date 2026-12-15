#
# File: CMakeLists.txt
#
# Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
#
# License: GPL-3.0-or-later
#

idf_component_register(
    SRCS
        "src/kct_touch_controllers.c"
        "src/kct_touch_controllers_profile.c"
        "src/kct_touch_controllers_events.c"
        "src/kct_touch_controllers_gt911_reset.c"
        "src/kct_touch_controllers_reset.c"
    INCLUDE_DIRS
        "include"
    REQUIRES
        esp_common
        esp_driver_i2c
        esp_driver_gpio
        esp_rom
        freertos
    PRIV_REQUIRES
        kct_device_configuration
        kct_io_expanders
)

target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu17 -Wall -Wextra -Werror)
include("${CMAKE_CURRENT_LIST_DIR}/../cmake/kct_build_configuration.cmake")
kct_apply_build_profile(${COMPONENT_LIB})

# End of file.
