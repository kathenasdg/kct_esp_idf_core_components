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

# Compile native tests and their production sources under the same optimisation policy.
include("${KCT_ROOT}/cmake/kct_build_configuration.cmake")
kct_get_build_profile_options(_kct_test_profile_options)
add_compile_options(${_kct_test_profile_options})

# Optional instrumentation applies only to native tests, never firmware or SDK builds.
option(KCT_TEST_COVERAGE "Instrument native tests with GCC gcov" OFF)
option(KCT_TEST_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
if(KCT_TEST_COVERAGE)
    if(NOT CMAKE_C_COMPILER_ID STREQUAL "GNU")
        message(FATAL_ERROR "KCT_TEST_COVERAGE requires GCC and matching gcov")
    endif()
    add_compile_options(--coverage)
    add_link_options(--coverage)
endif()
if(KCT_TEST_SANITIZERS)
    if(NOT CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
        message(FATAL_ERROR "KCT_TEST_SANITIZERS requires GCC or Clang with sanitizer runtimes")
    endif()
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
    add_link_options(-fsanitize=address,undefined)
endif()

# Generate host-only resource constants for each policy exercised by the tests.
function(kct_test_resource_configuration configuration KCT_TEST_DISPLAY_NATIVE_ASYNC KCT_TEST_MOTION_PSRAM_FIRST)
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/mocks/include/kct_resource_configuration.h.in"
        "${CMAKE_CURRENT_BINARY_DIR}/resource_configuration/${configuration}/kct_resource_configuration.h" @ONLY)
endfunction()

kct_test_resource_configuration(default 0 0)
kct_test_resource_configuration(display_async 1 0)
kct_test_resource_configuration(motion_psram 0 1)

# Compile each public header first in its own translation unit. Include its real path
# so a mock with the same filename cannot hide a missing dependency.
add_library(kct_public_headers OBJECT)
target_include_directories(kct_public_headers PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}/resource_configuration/default"
    "${CMAKE_CURRENT_SOURCE_DIR}/mocks/include" ${KCT_COMPONENT_HEADERS} "${KCT_ROOT}/common/include")
target_compile_options(kct_public_headers PRIVATE -Wall -Wextra -Werror)
file(GLOB_RECURSE public_headers CONFIGURE_DEPENDS RELATIVE "${KCT_ROOT}" "${KCT_ROOT}/kct_*/include/*.h")
foreach(header IN LISTS public_headers)
    set(source "${CMAKE_CURRENT_BINARY_DIR}/headers/${header}.c")
    file(GENERATE OUTPUT "${source}" CONTENT "#include \"${KCT_ROOT}/${header}\"\n")
    target_sources(kct_public_headers PRIVATE "${source}")
endforeach()


function(kct_test component name)
    set(target "${component}__${name}")
    set(sources "${CMAKE_CURRENT_SOURCE_DIR}/${component}/${name}/${component}_${name}_test.c")
    foreach(source IN LISTS ARGN)
        list(APPEND sources "${KCT_ROOT}/${component}/src/${source}")
    endforeach()
    add_executable(${target} ${sources})
    target_include_directories(${target}
        PRIVATE
            "${CMAKE_CURRENT_BINARY_DIR}/resource_configuration/default"
            "${CMAKE_CURRENT_SOURCE_DIR}/mocks/include"
            "${CMAKE_CURRENT_SOURCE_DIR}/support"
            ${KCT_COMPONENT_HEADERS}
            "${KCT_ROOT}/common/include"
    )
    target_compile_options(${target} PRIVATE -Wall -Wextra -Werror)
    add_test(NAME "${component}/${name}" COMMAND ${target})
endfunction()

# Compile the actual SPI and QSPI translation units with production resource headers. These targets check compilation
# only; the host fixtures do not implement hardware I/O.
include("${KCT_ROOT}/cmake/kct_resource_configuration.cmake")

# Run the real affinity resolver against generated one- and two-core configurations.
function(kct_test_affinity name cores KCT_BACKGROUND_TASK_CORE KCT_LVGL_FLUSH_TASK_CORE expected flush_expected)
    set(dir "${CMAKE_CURRENT_BINARY_DIR}/resource_configuration/${name}")
    kct_generate_resource_configuration("${dir}")
    configure_file(task_configuration/task_configuration_test.c.in "${dir}/test.c" @ONLY)
    add_executable(${name} "${dir}/test.c")
    target_include_directories(${name} PRIVATE "${dir}" mocks/include support)
    target_compile_options(${name} PRIVATE -Wall -Wextra -Werror)
    add_test(NAME task_configuration/${name} COMMAND ${name})
endfunction()

kct_test_affinity(dual_core 2 0 1 0 1)
kct_test_affinity(single_core 1 1 0 tskNO_AFFINITY 0)
kct_test_affinity(unpinned 2 -1 -1 tskNO_AFFINITY tskNO_AFFINITY)

function(kct_test_serial_transport_compile KCT_QSPI_BUFFER_COUNT KCT_DISPLAY_NATIVE_ASYNC KCT_SPI_REUSE_BUFFER)
    set(target "kct_serial_transport_compile_${KCT_QSPI_BUFFER_COUNT}")
    set(configuration "${CMAKE_CURRENT_BINARY_DIR}/resource_configuration/${target}")
    kct_generate_resource_configuration("${configuration}")
    add_library(${target} OBJECT
        "${KCT_ROOT}/kct_display_with_mcu_devices/src/kct_display_with_mcu_devices_spi.c"
        "${KCT_ROOT}/kct_display_with_mcu_devices/src/kct_display_with_mcu_devices_qspi.c")
    target_include_directories(${target} PRIVATE
        "${configuration}"
        "${CMAKE_CURRENT_SOURCE_DIR}/mocks/include"
        ${KCT_COMPONENT_HEADERS}
        "${KCT_ROOT}/common/include")
    target_compile_options(${target} PRIVATE -Wall -Wextra -Werror)
endfunction()

kct_test_serial_transport_compile(1 OFF OFF)
kct_test_serial_transport_compile(2 ON ON)

kct_test(kct_esp_microcontrollers radio_status
    kct_esp_microcontrollers_wireless.c
    kct_esp_microcontrollers_wireless_wifi.c
    kct_esp_microcontrollers_wireless_bluetooth.c
    kct_esp_microcontrollers_wireless_ble.c
    kct_esp_microcontrollers_wireless_classic.c
    kct_esp_microcontrollers_esp_now.c)
target_include_directories(kct_esp_microcontrollers__radio_status PRIVATE kct_esp_microcontrollers/radio_status)

# Check translation units whose full hardware paths are outside the host tests.
# An object library allows mutually exclusive backends to compile without linking them together.
add_library(kct_component_compile_checks OBJECT
    "${KCT_ROOT}/kct_audio_devices/src/kct_audio_devices_es8311.c"
    "${KCT_ROOT}/kct_display_with_mcu_devices/src/kct_display_with_mcu_devices.c"
    "${KCT_ROOT}/kct_display_with_mcu_devices/src/kct_display_with_mcu_devices_build_profile.c"
    "${KCT_ROOT}/kct_display_with_mcu_devices/src/kct_display_with_mcu_devices_chip.c"
    "${KCT_ROOT}/kct_display_with_mcu_devices/src/kct_display_with_mcu_devices_ili6485.c"
    "${KCT_ROOT}/kct_display_with_mcu_devices/src/kct_display_with_mcu_devices_nv3041a.c"
    "${KCT_ROOT}/kct_display_with_mcu_devices/src/kct_display_with_mcu_devices_protocol.c"
    "${KCT_ROOT}/kct_display_with_mcu_devices/src/kct_display_with_mcu_devices_qspi_disabled.c"
    "${KCT_ROOT}/kct_display_with_mcu_devices/src/kct_display_with_mcu_devices_rgb_disabled.c"
    "${KCT_ROOT}/kct_display_with_mcu_devices/src/kct_display_with_mcu_devices_control_gpio.c"
    "${KCT_ROOT}/kct_display_with_mcu_devices/src/kct_display_with_mcu_devices_software_spi.c"
    "${KCT_ROOT}/kct_display_with_mcu_devices/src/kct_display_with_mcu_devices_spi_disabled.c"
    "${KCT_ROOT}/kct_display_with_mcu_devices/src/kct_display_with_mcu_devices_st7262.c"
    "${KCT_ROOT}/kct_display_with_mcu_devices/src/kct_display_with_mcu_devices_st7701s.c"
    "${KCT_ROOT}/kct_display_with_mcu_devices/src/kct_display_with_mcu_devices_waveshare_4b.c"
    "${KCT_ROOT}/kct_esp_microcontrollers/src/kct_esp_microcontrollers_memory_diagnostics.c"
    "${KCT_ROOT}/kct_esp_microcontrollers/src/kct_esp_microcontrollers_performance_counter.c"
    "${KCT_ROOT}/kct_esp_microcontrollers/src/kct_esp_microcontrollers_performance_counter_disabled.c"
    "${KCT_ROOT}/kct_esp_microcontrollers/src/kct_esp_microcontrollers_wireless_ble_unavailable.c"
    "${KCT_ROOT}/kct_esp_microcontrollers/src/kct_esp_microcontrollers_wireless_classic_unavailable.c"
    "${KCT_ROOT}/kct_esp_microcontrollers/src/kct_esp_microcontrollers_wireless_wifi_unavailable.c"
    "${KCT_ROOT}/kct_mcu_development_devices/src/kct_mcu_development_devices.c"
    "${KCT_ROOT}/kct_mcu_development_devices/src/kct_mcu_development_devices_esp_now.c"
    "${KCT_ROOT}/kct_storage_controllers/src/kct_storage_controllers.c"
    "${KCT_ROOT}/kct_touch_controllers/src/kct_touch_controllers_gt911_reset.c"
)
target_include_directories(kct_component_compile_checks PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}/resource_configuration/default"
    "${CMAKE_CURRENT_SOURCE_DIR}/mocks/include" ${KCT_COMPONENT_HEADERS} "${KCT_ROOT}/common/include")
target_compile_options(kct_component_compile_checks PRIVATE -Wall -Wextra -Werror)

# Native kct_framework_version / version test.
kct_test(kct_framework_version version)

# Native kct_audio_devices / pcm_transfer test.
kct_test(
    kct_audio_devices
    pcm_transfer
    kct_audio_devices.c
)

# Exercise a non-1ms scheduler tick: the I2S driver still accepts milliseconds.
target_include_directories(kct_audio_devices__pcm_transfer BEFORE PRIVATE kct_audio_devices/pcm_transfer)

# Exercise real concurrent command processing with a host queue and mocked I2S transfers.
find_package(Threads REQUIRED)
set(audio_config "${CMAKE_CURRENT_BINARY_DIR}/resource_configuration/audio_worker")
kct_generate_resource_configuration("${audio_config}")
kct_test(kct_audio_devices worker kct_audio_devices_worker.c)
target_include_directories(kct_audio_devices__worker BEFORE PRIVATE kct_audio_devices/worker "${audio_config}")
target_link_libraries(kct_audio_devices__worker PRIVATE Threads::Threads)
set_tests_properties(kct_audio_devices/worker PROPERTIES TIMEOUT 15)

# Exercise host YAML parsing and descriptor input independently of board hardware.
kct_test(kct_device_configuration yaml_boundaries)
target_include_directories(kct_device_configuration__yaml_boundaries PRIVATE
    "${KCT_ROOT}/kct_device_configuration/tools")
target_sources(kct_device_configuration__yaml_boundaries PRIVATE
    "${KCT_ROOT}/kct_device_configuration/tools/kct_device_configuration_yaml_common.c")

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
kct_test(kct_display_with_mcu_devices serial_common
    kct_display_with_mcu_devices_serial_common.c
    kct_display_with_mcu_devices_control_gpio.c)
target_include_directories(kct_display_with_mcu_devices__serial_common PRIVATE
    "${KCT_ROOT}/kct_display_with_mcu_devices/src")
get_target_property(serial_sources kct_display_with_mcu_devices__serial_common SOURCES)
get_target_property(serial_includes kct_display_with_mcu_devices__serial_common INCLUDE_DIRECTORIES)
add_executable(kct_display_with_mcu_devices__serial_common_disabled ${serial_sources})
target_include_directories(kct_display_with_mcu_devices__serial_common_disabled PRIVATE ${serial_includes})
target_include_directories(kct_display_with_mcu_devices__serial_common BEFORE PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}/resource_configuration/display_async")
target_compile_options(kct_display_with_mcu_devices__serial_common_disabled PRIVATE -Wall -Wextra -Werror)
add_test(NAME kct_display_with_mcu_devices/serial_common_disabled
    COMMAND kct_display_with_mcu_devices__serial_common_disabled)

# Exercise complete serial transports with a mocked SPI driver and generated resource headers. Cover both
# persistent-buffer counts and the native asynchronous/reuse options.
function(kct_serial_transport_stream_test name buffer_count chunk_bytes async reuse)
    set(KCT_DISPLAY_BUS_TRANSFER_BYTES 8192)
    set(KCT_DISPLAY_NATIVE_TRANSFER_BYTES 8192)
    set(KCT_SPI_CHUNK_BYTES 8192)
    set(KCT_QSPI_BUFFER_COUNT "${buffer_count}")
    set(KCT_QSPI_CONFIGURED_CHUNK_BYTES "${chunk_bytes}")
    set(KCT_DISPLAY_NATIVE_ASYNC "${async}")
    set(KCT_SPI_REUSE_BUFFER "${reuse}")
    set(generated "${CMAKE_CURRENT_BINARY_DIR}/resource_configuration/${name}")
    kct_generate_resource_configuration("${generated}")
    add_executable(${name}
        "${CMAKE_CURRENT_SOURCE_DIR}/kct_display_with_mcu_devices/serial_stream/kct_display_with_mcu_devices_serial_stream_test.c"
        "${KCT_ROOT}/kct_display_with_mcu_devices/src/kct_display_with_mcu_devices_qspi.c"
        "${KCT_ROOT}/kct_display_with_mcu_devices/src/kct_display_with_mcu_devices_spi.c"
        "${KCT_ROOT}/kct_display_with_mcu_devices/src/kct_display_with_mcu_devices_control_gpio.c"
        "${KCT_ROOT}/kct_display_with_mcu_devices/src/kct_display_with_mcu_devices_serial_common.c")
    target_include_directories(${name} PRIVATE
        "${generated}"
        "${CMAKE_CURRENT_SOURCE_DIR}/mocks/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/support"
        ${KCT_COMPONENT_HEADERS})
    target_compile_options(${name} PRIVATE -Wall -Wextra -Werror)
    add_test(NAME "kct_display_with_mcu_devices/${name}" COMMAND ${name})
endfunction()
kct_serial_transport_stream_test(kct_serial_stream_single 1 8192 OFF OFF)
kct_serial_transport_stream_test(kct_serial_stream_double 2 4096 ON ON)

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

# Native kct_mcu_development_devices / wireless_reporting test.
kct_test(
    kct_mcu_development_devices
    wireless_reporting
    kct_mcu_development_devices_wireless.c
)

# Native kct_motion_control / two_link_kinematics test.
kct_test(
    kct_motion_control
    two_link_kinematics
    kct_motion_kinematics.c
    kct_motion_control.c
)

# Native shared file handling test.
kct_test(kct_storage_controllers file_common kct_storage_controllers_file_common.c)
target_include_directories(kct_storage_controllers__file_common PRIVATE
    "${KCT_ROOT}/kct_storage_controllers/src")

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

# Verify ownership and retryable cleanup of touch profile I2C buses.
kct_test(kct_touch_controllers profile_lifecycle kct_touch_controllers_profile.c)

# Native GT911 fresh report and transaction-count test.
kct_test(kct_touch_controllers gt911_fresh_reports kct_touch_controllers.c)
target_sources(kct_touch_controllers__gt911_fresh_reports PRIVATE
    "${KCT_ROOT}/kct_device_configuration/src/kct_device_configuration_capabilities.c")

# Native kct_touch_display_and_mcu_development_devices / display_forwarding test.
kct_test(
    kct_touch_display_and_mcu_development_devices
    display_forwarding
    kct_touch_display_and_mcu_development_devices.c
)

# These profile tests share validation and generated-profile mocks. Only pin ownership also needs the pin-claim
# implementation.
set(kct_profile_test_sources
    kct_device_configuration.c
    kct_device_configuration_validation.c
    kct_device_configuration_capabilities.c
    kct_device_configuration_gpio.c)
foreach(name IN ITEMS pin_ownership audio_profile_validation display_profile_validation)
    set(extra_sources)
    if(name STREQUAL "pin_ownership")
        list(APPEND extra_sources kct_device_configuration_pin_claims.c)
    endif()
    kct_test(kct_device_configuration ${name} ${kct_profile_test_sources} ${extra_sources})
    target_sources(kct_device_configuration__${name} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/mocks/src/kct_unit_test_build_profiles.c")
endforeach()

# Exercise the actual host generator and link its output into the firmware-facing API.
set(profile_root "${KCT_ROOT}/kct_device_configuration")
include("${profile_root}/tools/kct_device_generator.cmake")
add_executable(kct_profile_generator ${kct_generator_sources})
target_include_directories(kct_profile_generator PRIVATE "${profile_root}/include")
target_compile_options(kct_profile_generator PRIVATE -Wall -Wextra -Werror)
set(profile_test_dir "${CMAKE_CURRENT_SOURCE_DIR}/kct_device_configuration/generated_profiles")
add_test(NAME kct_device_configuration/device_selection
    COMMAND "${CMAKE_COMMAND}" "-Dcomponent=${profile_root}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/kct_device_configuration/device_selection.cmake")
foreach(board IN ITEMS generic espduino_s3 keyestudio_esp32_s3_pro guition_jc4827w543c waveshare_esp32_s3_touch_lcd_4b)
    set(yaml "${profile_root}/devices/${board}.yaml")
    set(output "${CMAKE_CURRENT_BINARY_DIR}/profile_${board}.c")
    add_custom_command(OUTPUT "${output}"
        COMMAND kct_profile_generator "${board}" "${yaml}" "${output}"
        DEPENDS kct_profile_generator "${yaml}" VERBATIM)
    set(target "kct_profile_${board}")
    add_executable(${target} "${profile_test_dir}/kct_device_configuration_generated_profiles_test.c" "${output}")
    target_sources(${target} PRIVATE "${profile_root}/src/kct_device_configuration_pin_claims.c")
    foreach(source IN LISTS kct_profile_test_sources)
        target_sources(${target} PRIVATE "${profile_root}/src/${source}")
    endforeach()
    target_include_directories(${target} PRIVATE "${profile_root}/include" mocks/include support)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Werror)
    add_test(NAME kct_device_configuration/generated_${board} COMMAND ${target} "${board}")
endforeach()
add_test(NAME kct_device_configuration/optional_sections
    COMMAND "${CMAKE_COMMAND}" "-Dgenerator=$<TARGET_FILE:kct_profile_generator>"
        "-Dprofile=${profile_root}/devices/guition_jc4827w543c.yaml"
        -P "${profile_test_dir}/optional_sections.cmake")

# Motion queue and recovery tests use the same production sources as two-link kinematics.
foreach(name IN ITEMS queue_execution fault_recovery)
    kct_test(kct_motion_control ${name} kct_motion_control.c kct_motion_kinematics.c)
endforeach()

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
    target_include_directories(${target}_psram BEFORE PRIVATE
        "${CMAKE_CURRENT_BINARY_DIR}/resource_configuration/motion_psram")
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
