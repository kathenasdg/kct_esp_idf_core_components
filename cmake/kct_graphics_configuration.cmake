#
# File: kct_graphics_configuration.cmake
#
# Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
#
# License: GPL-3.0-or-later
#

set(KCT_GRAPHICS_COMPILER_OPTIMIZATION "default" CACHE STRING "Graphics optimisation: default, speed or size")
set_property(CACHE KCT_GRAPHICS_COMPILER_OPTIMIZATION PROPERTY STRINGS default speed size)
set(KCT_LVGL_DRAW_UNITS 1 CACHE STRING "LVGL software draw units (1 or 2)")
set_property(CACHE KCT_LVGL_DRAW_UNITS PROPERTY STRINGS 1 2)

function(kct_graphics_apply_optimisation target)
    if(KCT_GRAPHICS_COMPILER_OPTIMIZATION STREQUAL "speed")
        target_compile_options(${target} PRIVATE -O2)
    elseif(KCT_GRAPHICS_COMPILER_OPTIMIZATION STREQUAL "size")
        target_compile_options(${target} PRIVATE -Os)
    elseif(NOT KCT_GRAPHICS_COMPILER_OPTIMIZATION STREQUAL "default")
        message(FATAL_ERROR "KCT_GRAPHICS_COMPILER_OPTIMIZATION must be default, speed or size")
    endif()
    if(NOT "${KCT_LVGL_DRAW_UNITS}" MATCHES "^[12]$")
        message(FATAL_ERROR "KCT_LVGL_DRAW_UNITS must be 1 or 2")
    endif()
endfunction()

function(kct_graphics_configure_lvgl target)
    kct_graphics_apply_optimisation(${target})
    if(KCT_LVGL_DRAW_UNITS STREQUAL "2")
        # LVGL's FreeRTOS integration is needed for parallel software drawing.
        target_compile_definitions(${target} PUBLIC LV_DRAW_SW_DRAW_UNIT_CNT=2 LV_USE_OS=LV_OS_FREERTOS)
    endif()
endfunction()

# End of file.
