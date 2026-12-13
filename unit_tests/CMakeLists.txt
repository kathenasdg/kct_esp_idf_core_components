#
# File: CMakeLists.txt
#
# Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
#
# License: GPL-3.0-or-later
#

cmake_minimum_required(VERSION 3.16)
project(kct_native_unit_tests LANGUAGES C)

enable_testing()

# Match the production component C17 language level without enabling compiler extensions.
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Locate the component tree relative to this CMakeLists.txt.
get_filename_component(KCT_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
file(GLOB KCT_COMPONENT_HEADERS LIST_DIRECTORIES true "${KCT_ROOT}/kct_*/include")

function(kct_test component name)
    set(target "${component}__${name}")
    set(sources
        "${CMAKE_CURRENT_SOURCE_DIR}/${component}/${name}/${component}_${name}_test.c"
    )
    foreach(source IN LISTS ARGN)
        list(APPEND sources "${KCT_ROOT}/${component}/src/${source}")
    endforeach()
    add_executable(${target} ${sources})
    target_include_directories(${target}
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/mocks/include"
            "${CMAKE_CURRENT_SOURCE_DIR}/support"
            ${KCT_COMPONENT_HEADERS}
            "${KCT_ROOT}/common/include"
    )
    target_compile_options(${target} PRIVATE -Wall -Wextra -Werror)
    add_test(NAME "${component}/${name}" COMMAND ${target})
endfunction()

# Native kct_audio_devices / pcm_transfer test.
kct_test(
    kct_audio_devices
    pcm_transfer
    kct_audio_controllers.c
)

# Native kct_device_configuration / capabilities test.
kct_test(
    kct_device_configuration
    capabilities
    kct_device_configuration_capabilities.c
    kct_device_configuration_gpio.c
)

# Native kct_device_session / session_lifecycle test.
kct_test(
    kct_device_session
    session_lifecycle
    kct_device_session.c
)

# Native kct_display_with_mcu_devices / co5300_configuration test.
kct_test(
    kct_display_with_mcu_devices
    co5300_configuration
    kct_display_with_mcu_devices_co5300.c
)

# Test the shared hardware serial helpers with native asynchronous transfers enabled and disabled.
kct_test(kct_display_with_mcu_devices serial_common kct_display_with_mcu_devices_serial_common.c)
target_include_directories(kct_display_with_mcu_devices__serial_common PRIVATE
    "${KCT_ROOT}/kct_display_with_mcu_devices/src")
target_compile_definitions(kct_display_with_mcu_devices__serial_common PRIVATE KCT_TEST_DISPLAY_NATIVE_ASYNC=1)
get_target_property(serial_sources kct_display_with_mcu_devices__serial_common SOURCES)
get_target_property(serial_includes kct_display_with_mcu_devices__serial_common INCLUDE_DIRECTORIES)
add_executable(kct_display_with_mcu_devices__serial_common_disabled ${serial_sources})
target_include_directories(kct_display_with_mcu_devices__serial_common_disabled PRIVATE ${serial_includes})
target_compile_definitions(kct_display_with_mcu_devices__serial_common_disabled PRIVATE KCT_TEST_DISPLAY_NATIVE_ASYNC=0)
target_compile_options(kct_display_with_mcu_devices__serial_common_disabled PRIVATE -Wall -Wextra -Werror)
add_test(NAME kct_display_with_mcu_devices/serial_common_disabled COMMAND kct_display_with_mcu_devices__serial_common_disabled)

# Native kct_esp_microcontrollers / esp_now_disabled test.
kct_test(
    kct_esp_microcontrollers
    esp_now_disabled
    kct_esp_microcontrollers_esp_now_unavailable.c
    kct_esp_microcontrollers_esp_now_status.c
)

# Native kct_io_expanders / tca9554_registers test.
kct_test(
    kct_io_expanders
    tca9554_registers
    kct_io_expanders_tca9554.c
)

# Native kct_lvgl_system / fps_meter test.
kct_test(
    kct_lvgl_system
    fps_meter
    kct_lvgl_system_fps_meter.c
)

# Native kct_mcu_based_development_devices / wireless_reporting test.
kct_test(
    kct_mcu_based_development_devices
    wireless_reporting
    kct_mcu_based_development_devices_wireless.c
)

# Native kct_motion_control / two_link_kinematics test.
kct_test(
    kct_motion_control
    two_link_kinematics
    kct_motion_kinematics.c
    kct_motion_control.c
)

# Native kct_motor_and_cnc_shields / cnc_limit_stop test.
kct_test(
    kct_motor_and_cnc_shields
    cnc_limit_stop
    kct_cnc_motion.c
)

# Native kct_storage_controllers / settings_recovery test.
kct_test(
    kct_storage_controllers
    settings_recovery
    kct_storage_controllers_settings.c
)

# Native kct_touch_controllers / touch_events test.
kct_test(
    kct_touch_controllers
    touch_events
    kct_touch_controllers_events.c
)

# Native kct_touch_display_controller / display_forwarding test.
kct_test(
    kct_touch_display_controller
    display_forwarding
    kct_touch_display_controller.c
)

# Native kct_device_configuration / pin_ownership test.
kct_test(
    kct_device_configuration
    pin_ownership
    kct_device_configuration.c
    kct_device_configuration_pin_claims.c
    kct_device_configuration_validation.c
    kct_device_configuration_capabilities.c
    kct_device_configuration_gpio.c
)
target_sources(kct_device_configuration__pin_ownership PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/mocks/src/kct_unit_test_build_profiles.c"
)

# Native kct_device_configuration / audio_profile_validation test.
kct_test(
    kct_device_configuration
    audio_profile_validation
    kct_device_configuration.c
    kct_device_configuration_validation.c
    kct_device_configuration_capabilities.c
    kct_device_configuration_gpio.c
)
target_sources(kct_device_configuration__audio_profile_validation PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/mocks/src/kct_unit_test_build_profiles.c"
)

# Native kct_device_configuration / display_profile_validation test.
kct_test(
    kct_device_configuration
    display_profile_validation
    kct_device_configuration.c
    kct_device_configuration_validation.c
    kct_device_configuration_capabilities.c
    kct_device_configuration_gpio.c
)
target_sources(kct_device_configuration__display_profile_validation PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/mocks/src/kct_unit_test_build_profiles.c"
)

# Native kct_motion_control / queue_execution test.
kct_test(
    kct_motion_control
    queue_execution
    kct_motion_control.c
    kct_motion_kinematics.c
)

# Native kct_motion_control / fault_recovery test.
kct_test(
    kct_motion_control
    fault_recovery
    kct_motion_control.c
    kct_motion_kinematics.c
)

# Native kct_touch_controllers / contact_transitions test.
kct_test(
    kct_touch_controllers
    contact_transitions
    kct_touch_controllers_events.c
)

# Native kct_lvgl_system / wake_event test.
kct_test(
    kct_lvgl_system
    wake_event
    kct_lvgl_system_events.c
)

# Native kct_storage_controllers / usb_unavailable test.
kct_test(
    kct_storage_controllers
    usb_unavailable
    kct_storage_controllers_usb_unsupported.c
)

# Native kct_esp_microcontrollers / optional_diagnostics test.
kct_test(
    kct_esp_microcontrollers
    optional_diagnostics
    kct_esp_microcontrollers_cpu_diagnostics_disabled.c
    kct_esp_microcontrollers_wireless_disabled.c
)

# Native kct_display_with_mcu_devices / st7796s_commands test.
kct_test(
    kct_display_with_mcu_devices
    st7796s_commands
    kct_display_with_mcu_devices_st7796s.c
)

# Native kct_storage_controllers / settings_failures test.
kct_test(
    kct_storage_controllers
    settings_failures
    kct_storage_controllers_settings.c
)

# Exercise motion with the original policy and with PSRAM enabled but unavailable.
foreach(target IN ITEMS kct_motion_control__two_link_kinematics
        kct_motion_control__queue_execution kct_motion_control__fault_recovery)
    target_sources(${target} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/mocks/src/kct_unit_test_heap_caps.c")
    get_target_property(sources ${target} SOURCES)
    get_target_property(includes ${target} INCLUDE_DIRECTORIES)
    add_executable(${target}_psram ${sources})
    target_include_directories(${target}_psram PRIVATE ${includes})
    target_compile_definitions(${target}_psram PRIVATE KCT_TEST_MOTION_PSRAM_FIRST)
    target_compile_options(${target}_psram PRIVATE -Wall -Wextra -Werror)
    string(REPLACE "__" "/" test_name "${target}")
    add_test(NAME "${test_name}_psram_fallback" COMMAND ${target}_psram)
endforeach()

# Test capability selection, allocation failure and zero-initialisation independently.
kct_test(kct_esp_microcontrollers cpu_memory)

# Test deadline arithmetic and both firmware backends with deterministic SDK doubles.
kct_test(kct_timers deadline kct_timer_deadline.c)
kct_test(kct_timers backend kct_timers.c kct_timer_deadline.c)
kct_test(kct_motion_control timed_update kct_motion_control_timed.c)
target_sources(kct_motion_control__timed_update PRIVATE "${KCT_ROOT}/kct_timers/src/kct_timer_deadline.c")

kct_test(kct_touch_controllers reset_sequence kct_touch_controllers_reset.c)

# End of file.
