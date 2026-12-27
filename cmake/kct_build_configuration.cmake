#
# File: kct_build_configuration.cmake
#
# Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
#
# License: GPL-3.0-or-later
#

# Keep the profile independent of ESP-IDF's sdkconfig and CMAKE_BUILD_TYPE. The component-local options follow the SDK's
# global compiler options.
set(KCT_BUILD_PROFILE "debug" CACHE STRING "KCT build profile: debug or balanced_release")
set_property(CACHE KCT_BUILD_PROFILE PROPERTY STRINGS debug balanced_release)

function(kct_get_build_profile_options output)
    if(KCT_BUILD_PROFILE STREQUAL "debug")
        set(_options -Og -g)
    elseif(KCT_BUILD_PROFILE STREQUAL "balanced_release")
        set(_options -O2 -g)
    else()
        message(FATAL_ERROR "KCT_BUILD_PROFILE must be debug or balanced_release (got '${KCT_BUILD_PROFILE}')")
    endif()
    set(${output} ${_options} PARENT_SCOPE)
endfunction()

function(kct_apply_build_profile target)
    kct_get_build_profile_options(_options)
    target_compile_options(${target} PRIVATE ${_options})
endfunction()

# Apply KCT's common warning and language policy only to framework components. Third-party libraries may use
# kct_apply_build_profile() without these flags.
function(kct_configure_component target)
    target_compile_options(${target} PRIVATE -std=gnu17 -Wall -Wextra -Werror)
    kct_apply_build_profile(${target})
endfunction()

# End of file.
