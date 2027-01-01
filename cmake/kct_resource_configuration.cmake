#
# File: kct_resource_configuration.cmake
#
# Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
#
# License: GPL-3.0-or-later
#

option(KCT_LVGL_ASYNC_FLUSH "Use the LVGL asynchronous flush worker" OFF)
option(KCT_DISPLAY_NATIVE_ASYNC "Enable native asynchronous display transfers" OFF)
option(KCT_SPI_REUSE_BUFFER "Keep a persistent SPI conversion buffer" OFF)
option(KCT_LVGL_INTERNAL_FIRST "Prefer internal memory for LVGL buffers" OFF)
option(KCT_MOTION_PSRAM_FIRST "Prefer PSRAM for task-owned motion planning storage" OFF)
option(KCT_CPU_DIAGNOSTICS_PSRAM_FIRST "Prefer PSRAM for CPU diagnostic snapshots" ON)

set(KCT_LVGL_DRAW_UNITS 1 CACHE STRING "LVGL software draw units (1 or 2)")
set_property(CACHE KCT_LVGL_DRAW_UNITS PROPERTY STRINGS 1 2)

set(KCT_LVGL_BUFFER_BYTES 16384 CACHE STRING "Preferred LVGL draw buffer size in bytes")
set(KCT_DISPLAY_NATIVE_TRANSFER_BYTES 8192 CACHE STRING "Maximum native asynchronous transfer size")
set(KCT_DISPLAY_BUS_TRANSFER_BYTES 8192 CACHE STRING "SPI bus maximum transfer size")
set(KCT_QSPI_CONFIGURED_CHUNK_BYTES 8192 CACHE STRING "QSPI DMA chunk size")
set(KCT_QSPI_BUFFER_COUNT 1 CACHE STRING "Number of persistent QSPI DMA buffers (1 or 2)")
set(KCT_SPI_CHUNK_BYTES 8192 CACHE STRING "SPI conversion chunk size")
set(KCT_RGB_BOUNCE_BUFFER_ROWS 0 CACHE STRING "RGB bounce buffer rows (0 disables)")
set(KCT_MOTION_DEFAULT_QUEUE_CAPACITY 8 CACHE STRING "Default motion queue capacity (2-8)")
set(KCT_AUDIO_TASK_CORE -1 CACHE STRING "Audio worker affinity (-1 unpinned, 0 or 1)")
set(KCT_CONTROL_TASK_CORE -1 CACHE STRING "Motion and touch worker affinity (-1 unpinned, 0 or 1)")
set(KCT_BACKGROUND_TASK_CORE -1 CACHE STRING "Background worker affinity (-1 unpinned, 0 or 1)")
set(KCT_LVGL_FLUSH_TASK_CORE "${KCT_BACKGROUND_TASK_CORE}" CACHE STRING "LVGL flush task affinity")
set_property(CACHE KCT_AUDIO_TASK_CORE KCT_CONTROL_TASK_CORE PROPERTY STRINGS -1 0 1)
set_property(CACHE KCT_BACKGROUND_TASK_CORE KCT_LVGL_FLUSH_TASK_CORE PROPERTY STRINGS -1 0 1)

set(_kct_resource_template_dir "${CMAKE_CURRENT_LIST_DIR}")

function(kct_generate_resource_configuration output_dir)
    if(NOT "${KCT_LVGL_DRAW_UNITS}" MATCHES "^[12]$")
        message(FATAL_ERROR "KCT_LVGL_DRAW_UNITS must be 1 or 2")
    endif()
    foreach(_name IN ITEMS KCT_LVGL_BUFFER_BYTES KCT_DISPLAY_NATIVE_TRANSFER_BYTES
            KCT_DISPLAY_BUS_TRANSFER_BYTES KCT_QSPI_CONFIGURED_CHUNK_BYTES KCT_SPI_CHUNK_BYTES)
        if(NOT "${${_name}}" MATCHES "^[1-9][0-9]*$" OR "${${_name}}" GREATER 2147483647)
            message(FATAL_ERROR "${_name} must be a positive integer no larger than INT_MAX")
        endif()
    endforeach()
    foreach(_name IN ITEMS KCT_QSPI_CONFIGURED_CHUNK_BYTES KCT_SPI_CHUNK_BYTES)
        math(EXPR _remainder "${${_name}} % 4")
        if(${${_name}} LESS 64 OR NOT _remainder EQUAL 0)
            message(FATAL_ERROR "${_name} must be at least 64 and divisible by four")
        endif()
    endforeach()
    foreach(_name IN ITEMS KCT_DISPLAY_NATIVE_TRANSFER_BYTES KCT_QSPI_CONFIGURED_CHUNK_BYTES KCT_SPI_CHUNK_BYTES)
        if(${${_name}} GREATER KCT_DISPLAY_BUS_TRANSFER_BYTES)
            message(FATAL_ERROR "${_name} exceeds KCT_DISPLAY_BUS_TRANSFER_BYTES")
        endif()
    endforeach()
    if(NOT "${KCT_QSPI_BUFFER_COUNT}" MATCHES "^[12]$")
        message(FATAL_ERROR "KCT_QSPI_BUFFER_COUNT must be 1 or 2")
    endif()
    if(NOT "${KCT_MOTION_DEFAULT_QUEUE_CAPACITY}" MATCHES "^[2-8]$")
        message(FATAL_ERROR "KCT_MOTION_DEFAULT_QUEUE_CAPACITY must be 2-8")
    endif()
    if(NOT "${KCT_RGB_BOUNCE_BUFFER_ROWS}" MATCHES "^(0|[1-9][0-9]*)$" OR KCT_RGB_BOUNCE_BUFFER_ROWS GREATER 2147483647)
        message(FATAL_ERROR "KCT_RGB_BOUNCE_BUFFER_ROWS must be a non-negative integer")
    endif()
    foreach(_name IN ITEMS KCT_BACKGROUND_TASK_CORE KCT_LVGL_FLUSH_TASK_CORE KCT_AUDIO_TASK_CORE KCT_CONTROL_TASK_CORE)
        if(NOT "${${_name}}" MATCHES "^(-1|0|1)$")
            message(FATAL_ERROR "${_name} must be -1, 0 or 1")
        endif()
    endforeach()
    # Convert CMake booleans to C integer constant expressions without changing cache options.
    foreach(_name IN ITEMS KCT_LVGL_ASYNC_FLUSH KCT_DISPLAY_NATIVE_ASYNC KCT_SPI_REUSE_BUFFER
            KCT_LVGL_INTERNAL_FIRST KCT_MOTION_PSRAM_FIRST KCT_CPU_DIAGNOSTICS_PSRAM_FIRST)
        if(${_name})
            set(${_name}_VALUE 1)
        else()
            set(${_name}_VALUE 0)
        endif()
    endforeach()
    file(MAKE_DIRECTORY "${output_dir}")
    configure_file("${_kct_resource_template_dir}/kct_resource_configuration.h.in"
        "${output_dir}/kct_resource_configuration.h" @ONLY)
    configure_file("${_kct_resource_template_dir}/kct_task_configuration.h"
        "${output_dir}/kct_task_configuration.h" COPYONLY)
endfunction()

# End of file.
