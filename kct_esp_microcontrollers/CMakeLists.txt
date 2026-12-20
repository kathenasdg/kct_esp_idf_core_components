#
# File: CMakeLists.txt
#
# Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
#
# License: GPL-3.0-or-later
#

# Inspect configured radios already included by the application. Display-only applications can
# disable wireless checks to compile only the disabled implementations.
if(NOT DEFINED KCT_ENABLE_WIRELESS_CHECKS)
    set(KCT_ENABLE_WIRELESS_CHECKS ON CACHE BOOL
        "Include read-only wireless driver readiness checks")
endif()

set(_kct_sources
    "src/kct_esp_microcontrollers.c"
    "src/kct_esp_microcontrollers_memory_diagnostics.c"
    "src/kct_esp_microcontrollers_esp_now_status.c")

set(_kct_wireless_private_dependencies)
set(_kct_wifi_driver_needed OFF)
set(_kct_bluetooth_driver_needed OFF)

if(KCT_ENABLE_WIRELESS_CHECKS)
    # SDK configuration and the resolved component graph are not available during the
    # early requirements pass. Source selection is evaluated again during actual registration.
    # In the legacy ESP-IDF build system, BUILD_COMPONENTS identifies the selected components.
    set(_kct_build_components)
    if(NOT CMAKE_SCRIPT_MODE_FILE)
        idf_build_get_property(_kct_build_components BUILD_COMPONENTS)
    endif()

    # Only compile drivers whose SDK capabilities are enabled and whose component is present.
    # An empty graph (early expansion or a build system without BUILD_COMPONENTS) leaves
    # the decision to the SDK configuration.
    # All runtime code is ordinary C; unavailable modes use separate typed implementations.
    list(APPEND _kct_sources
        "src/kct_esp_microcontrollers_wireless.c")
    if(CONFIG_ESP_WIFI_ENABLED AND CONFIG_SOC_WIFI_SUPPORTED AND
       (NOT _kct_build_components OR "esp_wifi" IN_LIST _kct_build_components))
        set(_kct_wifi_driver_needed ON)
        list(APPEND _kct_sources
            "src/kct_esp_microcontrollers_wireless_wifi.c")
        list(APPEND _kct_wireless_private_dependencies esp_wifi)
    else()
        list(APPEND _kct_sources
            "src/kct_esp_microcontrollers_wireless_wifi_unavailable.c")
    endif()
    if(CONFIG_BT_ENABLED AND CONFIG_SOC_BT_SUPPORTED AND
       (NOT _kct_build_components OR "bt" IN_LIST _kct_build_components))
        if(CONFIG_BT_CLASSIC_ENABLED AND
            CONFIG_SOC_BT_CLASSIC_SUPPORTED)
            list(APPEND _kct_sources
                "src/kct_esp_microcontrollers_wireless_classic.c")
            set(_kct_bluetooth_driver_needed ON)
        else()
            list(APPEND _kct_sources
                "src/kct_esp_microcontrollers_wireless_classic_unavailable.c")
        endif()
        if(CONFIG_BT_BLE_ENABLED OR CONFIG_BT_NIMBLE_ENABLED)
            list(APPEND _kct_sources
                "src/kct_esp_microcontrollers_wireless_ble.c")
            set(_kct_bluetooth_driver_needed ON)
        else()
            list(APPEND _kct_sources
                "src/kct_esp_microcontrollers_wireless_ble_unavailable.c")
        endif()
    else()
        list(APPEND _kct_sources
            "src/kct_esp_microcontrollers_wireless_classic_unavailable.c"
            "src/kct_esp_microcontrollers_wireless_ble_unavailable.c")
    endif()
    if(_kct_bluetooth_driver_needed)
        list(APPEND _kct_sources
            "src/kct_esp_microcontrollers_wireless_bluetooth.c")
        list(APPEND _kct_wireless_private_dependencies bt)
    endif()
    # ESP-NOW driver calls are valid only when the selected target has
    # native Wi-Fi and the local Wi-Fi component is enabled. Select one
    # implementation here rather than compiling conditional C branches.
    if(_kct_wifi_driver_needed)
        list(APPEND _kct_sources
            "src/kct_esp_microcontrollers_esp_now.c")
    else()
        list(APPEND _kct_sources
            "src/kct_esp_microcontrollers_esp_now_unavailable.c")
    endif()
else()
    list(APPEND _kct_sources
        "src/kct_esp_microcontrollers_wireless_disabled.c")
endif()

if(KCT_ENABLE_EXECUTION_PROFILING)
    list(APPEND _kct_sources
        "src/kct_esp_microcontrollers_performance_counter.c")
else()
    list(APPEND _kct_sources
        "src/kct_esp_microcontrollers_performance_counter_disabled.c")
endif()

# Runtime statistics are a Kconfig feature, not available in every target build.
if(CONFIG_FREERTOS_USE_TRACE_FACILITY AND CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS)
    list(APPEND _kct_sources "src/kct_esp_microcontrollers_cpu_diagnostics.c")
else()
    list(APPEND _kct_sources "src/kct_esp_microcontrollers_cpu_diagnostics_disabled.c")
endif()

idf_component_register(
    SRCS ${_kct_sources}
    INCLUDE_DIRS "include"
    REQUIRES esp_common esp_driver_gpio spi_flash heap esp_hw_support
        esp_system log freertos esp_timer
)

# ESP-IDF expands REQUIRES/PRIV_REQUIRES before loading sdkconfig. A CONFIG-dependent
# PRIV_REQUIRES list is therefore empty during dependency discovery, even when the
# final source list contains real radio drivers. Attach the selected dependencies
# after registration instead. Applications which use a radio declare esp_wifi and/or
# bt themselves; this read-only component does not pull unused radios into lean builds.
if(_kct_wireless_private_dependencies)
    idf_component_optional_requires(PRIVATE ${_kct_wireless_private_dependencies})
endif()

include("${CMAKE_CURRENT_LIST_DIR}/../cmake/kct_build_configuration.cmake")
kct_configure_component(${COMPONENT_LIB})

include("${CMAKE_CURRENT_LIST_DIR}/../cmake/kct_resource_configuration.cmake")
kct_generate_resource_configuration("${CMAKE_CURRENT_BINARY_DIR}/kct_generated")
target_include_directories(${COMPONENT_LIB} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/../common/include"
    "${CMAKE_CURRENT_BINARY_DIR}/kct_generated")

# End of file.
