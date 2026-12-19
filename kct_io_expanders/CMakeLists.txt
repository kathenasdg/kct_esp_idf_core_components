#
# File: CMakeLists.txt
#
# Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
#
# License: GPL-3.0-or-later
#

# TCA9554 register transactions use an application-owned I2C bus.
# Display serial setup and speaker power use one borrowed expander object.
idf_component_register(
    SRCS
        "src/kct_io_expanders_tca9554.c"
    INCLUDE_DIRS
        "include"
    REQUIRES
        esp_driver_i2c
        esp_common
        freertos
)

include("${CMAKE_CURRENT_LIST_DIR}/../cmake/kct_build_configuration.cmake")
kct_configure_component(${COMPONENT_LIB})

# End of file.
