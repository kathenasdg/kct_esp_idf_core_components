#
# File: CMakeLists.txt
#
# Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
#
# License: GPL-3.0-or-later
#

include("${CMAKE_CURRENT_LIST_DIR}/../cmake/kct_resource_configuration.cmake")
if(KCT_LVGL_ASYNC_FLUSH)
    set(_kct_flush_source "src/kct_lvgl_system_flush_async.c")
else()
    set(_kct_flush_source "src/kct_lvgl_system_flush_sync.c")
endif()

idf_component_register(
    SRCS
        "src/kct_lvgl_system.c"
        "src/kct_lvgl_system_events.c"
        "src/kct_lvgl_system_fps_meter.c"
        ${_kct_flush_source}
    INCLUDE_DIRS
        "include"
    REQUIRES
        esp_common
        esp_timer
        heap
        freertos
        lvgl
        kct_display_with_mcu_devices
        kct_touch_display_controller
)

target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu17 -Wall -Wextra -Werror)

kct_generate_resource_configuration("${CMAKE_CURRENT_BINARY_DIR}/kct_generated")
target_include_directories(${COMPONENT_LIB} PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}/kct_generated")

include("${CMAKE_CURRENT_LIST_DIR}/../cmake/kct_graphics_configuration.cmake")
kct_graphics_apply_optimisation(${COMPONENT_LIB})
if(KCT_GRAPHICS_COMPILER_OPTIMIZATION MATCHES "^(speed|size)$" OR
   KCT_LVGL_DRAW_UNITS STREQUAL "2")
    # Read the requested property from the ESP-IDF component registry.
    idf_component_get_property(_kct_lvgl_library lvgl__lvgl COMPONENT_LIB)
    kct_graphics_configure_lvgl(${_kct_lvgl_library})
endif()

target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../common/include")

# End of file.
