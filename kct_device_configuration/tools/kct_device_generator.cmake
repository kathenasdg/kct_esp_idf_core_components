#
# File: kct_device_generator.cmake
#
# License: GPL-3.0-or-later
#

# Keep native tests and the ESP-IDF host command on the same source list.
set(kct_generator_sources
    "${CMAKE_CURRENT_LIST_DIR}/kct_device_profile_generator.c"
    "${CMAKE_CURRENT_LIST_DIR}/kct_device_configuration_yaml_common.c"
    "${CMAKE_CURRENT_LIST_DIR}/kct_device_configuration_display_with_mcu_devices_config_generator.c"
    "${CMAKE_CURRENT_LIST_DIR}/kct_device_configuration_mcu_development_devices_config_generator.c"
    "${CMAKE_CURRENT_LIST_DIR}/../src/kct_device_configuration_capabilities.c")
set(kct_generator_headers
    "${CMAKE_CURRENT_LIST_DIR}/../src/kct_device_configuration_gpio_rules.h"
    "${CMAKE_CURRENT_LIST_DIR}/kct_device_profile_generator.h"
    "${CMAKE_CURRENT_LIST_DIR}/kct_device_configuration_yaml_common.h"
    "${CMAKE_CURRENT_LIST_DIR}/../include/kct_device_configuration_board_model.h"
    "${CMAKE_CURRENT_LIST_DIR}/../include/kct_device_configuration_capabilities.h")

# End of file.
