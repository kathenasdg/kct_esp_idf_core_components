#
# File: CMakeLists.txt
#
# Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
#
# License: GPL-3.0-or-later
#

option(KCT_AUDIO_ASYNC "Build the optional I2S audio worker" OFF)

# Sound is separate from the screen driver. Boards without an I2S codec do not allocate channels merely because they
# have a display.
idf_component_register(
    SRCS "src/kct_audio_devices.c"
         "src/kct_audio_devices_es8311.c"
    INCLUDE_DIRS
        "include"
    REQUIRES
        esp_common
        esp_driver_i2s
        esp_driver_gpio
        esp_driver_i2c
        kct_io_expanders
        freertos
        kct_device_configuration
)

include("${CMAKE_CURRENT_LIST_DIR}/../cmake/kct_build_configuration.cmake")
kct_configure_component(${COMPONENT_LIB})

if(KCT_AUDIO_ASYNC)
    include("${CMAKE_CURRENT_LIST_DIR}/../cmake/kct_resource_configuration.cmake")
    kct_generate_resource_configuration("${CMAKE_CURRENT_BINARY_DIR}/kct_generated")
    target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/kct_generated")
    target_sources(${COMPONENT_LIB} PRIVATE "src/kct_audio_devices_worker.c")
endif()

# End of file.
