#
# File: CMakeLists.txt
#
# Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
#
# License: GPL-3.0-or-later
#

# ESP-IDF reads dependencies in script mode before the application cache is available.
if(NOT CMAKE_SCRIPT_MODE_FILE)
    set(device_dir "${CMAKE_CURRENT_LIST_DIR}/devices")
    file(GLOB profiles LIST_DIRECTORIES false RELATIVE "${device_dir}" "${device_dir}/*.yaml")
    list(TRANSFORM profiles REPLACE "[.]yaml$" "")

    if(NOT DEFINED KCT_DEVICE_PROFILE OR "${KCT_DEVICE_PROFILE}" STREQUAL "")
        message(FATAL_ERROR "KCT_DEVICE_PROFILE is required. Available profiles: ${profiles}")
    endif()

    list(FIND profiles "${KCT_DEVICE_PROFILE}" profile_index)
    if(NOT "${KCT_DEVICE_PROFILE}" MATCHES "^[a-z0-9_]+$" OR profile_index EQUAL -1)
        message(FATAL_ERROR "Unknown KCT_DEVICE_PROFILE '${KCT_DEVICE_PROFILE}'. Available profiles: ${profiles}")
    endif()

    set(device_yaml "${device_dir}/${KCT_DEVICE_PROFILE}.yaml")
    set(device_source "${CMAKE_CURRENT_BINARY_DIR}/kct_device_${KCT_DEVICE_PROFILE}.c")
endif()

# Register before defining host build commands. ESP-IDF also evaluates this file during dependency discovery.
idf_component_register(
    SRCS
        "src/kct_device_configuration.c"
        "src/kct_device_configuration_gpio.c"
        "src/kct_device_configuration_capabilities.c"
        "src/kct_device_configuration_validation.c"
        "src/kct_device_configuration_pin_claims.c"
        "${device_source}"
    INCLUDE_DIRS "include"
    REQUIRES esp_driver_gpio
)

find_program(KCT_DEVICE_CONFIGURATION_HOST_CC NAMES cc gcc clang NO_CMAKE_FIND_ROOT_PATH)
if(NOT KCT_DEVICE_CONFIGURATION_HOST_CC)
    message(FATAL_ERROR "Set KCT_DEVICE_CONFIGURATION_HOST_CC to a native C compiler for YAML generation.")
endif()

include("${CMAKE_CURRENT_LIST_DIR}/tools/kct_device_generator.cmake")
set(generator "${CMAKE_CURRENT_BINARY_DIR}/kct_device_profile_generator")
if(CMAKE_HOST_WIN32)
    string(APPEND generator ".exe")
endif()

add_custom_command(
    OUTPUT "${generator}"
    COMMAND "${KCT_DEVICE_CONFIGURATION_HOST_CC}" -std=gnu17 -O0 -Wall -Wextra -Werror
        "-I${CMAKE_CURRENT_LIST_DIR}/include" ${kct_generator_sources} -o "${generator}"
    DEPENDS ${kct_generator_sources} ${kct_generator_headers}
    COMMENT "Building the native KCT device profile generator"
    VERBATIM
)

add_custom_command(
    OUTPUT "${device_source}"
    COMMAND "${generator}" "${KCT_DEVICE_PROFILE}" "${device_yaml}" "${device_source}"
    DEPENDS "${generator}" "${device_yaml}"
    COMMENT "Generating KCT configuration for ${KCT_DEVICE_PROFILE}"
    VERBATIM
)

include("${CMAKE_CURRENT_LIST_DIR}/../cmake/kct_build_configuration.cmake")

kct_configure_component(${COMPONENT_LIB})

# End of file.
