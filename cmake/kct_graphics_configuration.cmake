#
# File: kct_graphics_configuration.cmake
#
# Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
#
# License: GPL-3.0-or-later
#

set(KCT_GRAPHICS_COMPILER_OPTIMIZATION "default" CACHE STRING "Graphics optimisation: default, speed or size")
set_property(CACHE KCT_GRAPHICS_COMPILER_OPTIMIZATION PROPERTY STRINGS default speed size)

function(kct_graphics_apply_optimisation target)
    if(KCT_GRAPHICS_COMPILER_OPTIMIZATION STREQUAL "speed")
        target_compile_options(${target} PRIVATE -O2)
    elseif(KCT_GRAPHICS_COMPILER_OPTIMIZATION STREQUAL "size")
        target_compile_options(${target} PRIVATE -Os)
    elseif(NOT KCT_GRAPHICS_COMPILER_OPTIMIZATION STREQUAL "default")
        message(FATAL_ERROR "KCT_GRAPHICS_COMPILER_OPTIMIZATION must be default, speed or size")
    endif()
endfunction()

# End of file.
