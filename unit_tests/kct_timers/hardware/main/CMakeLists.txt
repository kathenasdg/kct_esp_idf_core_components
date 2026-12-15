#
# File: CMakeLists.txt
#
# Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
#
# License: GPL-3.0-or-later
#

idf_component_register(SRCS "kct_timer_hardware_test.c" PRIV_REQUIRES kct_timers heap freertos)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu17 -Wall -Wextra -Werror)
include("${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/kct_build_configuration.cmake")
kct_apply_build_profile(${COMPONENT_LIB})

# End of file.
