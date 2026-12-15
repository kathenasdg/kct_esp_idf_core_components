#
# File: CMakeLists.txt
#
# Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
#
# License: GPL-3.0-or-later
#

# Keep the normal build fully compatible. An application may choose qspi,
# spi, rgb, or software_spi to reduce unused transport compilation.
if(NOT DEFINED KCT_DISPLAY_BACKENDS)
    set(KCT_DISPLAY_BACKENDS "all" CACHE STRING
        "Display backends: all, qspi, spi, rgb or software_spi")
endif()

set(_kct_display_choices all qspi spi rgb software_spi)

if(NOT KCT_DISPLAY_BACKENDS IN_LIST _kct_display_choices)
    message(FATAL_ERROR "Unknown KCT_DISPLAY_BACKENDS selection")
endif()

# Keep the common API and each controller chip in every backend build.
# Chip validation must still reject unsupported transports before GPIO access.
set(_kct_display_sources
    "src/kct_display_with_mcu_devices.c"
    "src/kct_display_with_mcu_devices_build_profile.c"
    "src/kct_display_with_mcu_devices_waveshare_4b.c"
    "src/kct_display_with_mcu_devices_protocol.c"
    "src/kct_display_with_mcu_devices_software_spi.c"
    "src/kct_display_with_mcu_devices_chip.c"
    "src/kct_display_with_mcu_devices_nv3041a.c"
    "src/kct_display_with_mcu_devices_ili6485.c"
    "src/kct_display_with_mcu_devices_st7796s.c"
    "src/kct_display_with_mcu_devices_co5300.c")

# Share hardware SPI helpers only when at least one hardware serial backend is built.
if(KCT_DISPLAY_BACKENDS STREQUAL "all" OR
   KCT_DISPLAY_BACKENDS STREQUAL "spi" OR
   KCT_DISPLAY_BACKENDS STREQUAL "qspi")
    list(APPEND _kct_display_sources "src/kct_display_with_mcu_devices_serial_common.c")
endif()

# Include one implementation per transport, using typed rejection stubs for
# backends that were deliberately excluded at configuration time.
if(KCT_DISPLAY_BACKENDS STREQUAL "all" OR
   KCT_DISPLAY_BACKENDS STREQUAL "qspi")
    list(APPEND _kct_display_sources
        "src/kct_display_with_mcu_devices_qspi.c")
else()
    list(APPEND _kct_display_sources
        "src/kct_display_with_mcu_devices_qspi_disabled.c")
endif()
if(KCT_DISPLAY_BACKENDS STREQUAL "all" OR
   KCT_DISPLAY_BACKENDS STREQUAL "spi")
    list(APPEND _kct_display_sources
        "src/kct_display_with_mcu_devices_spi.c")
else()
    list(APPEND _kct_display_sources
        "src/kct_display_with_mcu_devices_spi_disabled.c")
endif()
if((KCT_DISPLAY_BACKENDS STREQUAL "all" OR
    KCT_DISPLAY_BACKENDS STREQUAL "rgb") AND
   (CONFIG_SOC_LCD_RGB_SUPPORTED OR CONFIG_SOC_LCDCAM_RGB_LCD_SUPPORTED))
    list(APPEND _kct_display_sources
        "src/kct_display_with_mcu_devices_rgb.c"
        "src/kct_display_with_mcu_devices_st7701s.c"
        "src/kct_display_with_mcu_devices_st7262.c")
else()
    list(APPEND _kct_display_sources
        "src/kct_display_with_mcu_devices_rgb_disabled.c")
endif()

idf_component_register(
    SRCS
        ${_kct_display_sources}
    INCLUDE_DIRS
        "include"
    REQUIRES
        esp_common
        esp_driver_gpio
        freertos
        esp_driver_spi
        heap
        esp_lcd
        kct_device_configuration
        kct_io_expanders
        kct_esp_microcontrollers
    PRIV_REQUIRES
        esp_rom
        esp_hw_support
)

target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu17 -Wall -Wextra -Werror)
include("${CMAKE_CURRENT_LIST_DIR}/../cmake/kct_build_configuration.cmake")
kct_apply_build_profile(${COMPONENT_LIB})

include("${CMAKE_CURRENT_LIST_DIR}/../cmake/kct_resource_configuration.cmake")
kct_generate_resource_configuration("${CMAKE_CURRENT_BINARY_DIR}/kct_generated")
target_include_directories(${COMPONENT_LIB} PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}/kct_generated")

include("${CMAKE_CURRENT_LIST_DIR}/../cmake/kct_graphics_configuration.cmake")
kct_graphics_apply_optimisation(${COMPONENT_LIB})

# End of file.
