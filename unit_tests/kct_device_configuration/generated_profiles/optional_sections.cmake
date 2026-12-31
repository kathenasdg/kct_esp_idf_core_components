#
# File: optional_sections.cmake
#
# License: GPL-3.0-or-later
#

cmake_minimum_required(VERSION 3.16)
file(READ "${profile}" original)
set(input "${CMAKE_CURRENT_BINARY_DIR}/optional.yaml")
set(output "${CMAKE_CURRENT_BINARY_DIR}/optional.c")

function(check_profile label contents expected)
    file(WRITE "${input}" "${contents}")
    file(REMOVE "${output}")
    execute_process(COMMAND "${generator}" guition_jc4827w543c "${input}" "${output}"
        RESULT_VARIABLE result ERROR_VARIABLE message_text)
    if(expected STREQUAL "reject")
        if(NOT result STREQUAL "1" OR EXISTS "${output}")
            message(FATAL_ERROR "${label} was not rejected cleanly. ${message_text}")
        endif()
    else()
        if(NOT result STREQUAL "0")
            message(FATAL_ERROR "${label} failed. ${message_text}")
        endif()
        file(READ "${output}" generated)
        string(FIND "${generated}" "${expected}" position)
        if(position EQUAL -1)
            message(FATAL_ERROR "${label} did not emit ${expected}")
        endif()
    endif()
endfunction()

string(FIND "${original}" "\naudio:" start)
string(SUBSTRING "${original}" 0 ${start} without_audio)
check_profile(no_audio "${without_audio}" ".audio.output_enabled = false")
string(FIND "${original}" "\ntouch:" start)
string(SUBSTRING "${original}" 0 ${start} display_only)
check_profile(no_touch "${display_only}" ".touch_runtime_supported = false")
string(REPLACE "data_in_gpio: -1" "data_in_gpio: 0" duplex "${original}")
check_profile(gpio_zero "${duplex}" ".audio.input_enabled = true")
string(REPLACE "data_out_gpio: 41" "data_out_gpio: -1" disconnected "${original}")
check_profile(disconnected "${disconnected}" reject)
string(REPLACE "sd_card_clock: 12" "" incomplete "${original}")
string(REPLACE "sd_card_clock: 12" "sd_card_clock: 10" conflict "${original}")
check_profile(shared_sd_pin "${conflict}" reject)
check_profile(partial_storage "${incomplete}" reject)
string(REPLACE "id: guition_jc4827w543c" "id: generic" wrong_id "${original}")
check_profile(wrong_id "${wrong_id}" reject)
check_profile(partial_audio "${without_audio}\naudio:\n  interface: I2S\n" reject)
check_profile(empty_audio "${without_audio}\naudio:\n" reject)
check_profile(duplicate "${original}\ndisplay:\n  width: 12\n" reject)
check_profile(unknown "${original}\nunknown:\n  value: 1\n" reject)
check_profile(old_flag "${without_audio}\n  runtime_supported: 1\n" reject)
foreach(pair IN ITEMS "sd_card_clock: 12|63" "usb_data_plus: 20|63" "usb_data_minus: 19|20"
        "usb_data_minus: 19|-1" "usb_data_plus: 20|-1" "clock_gpio: 47|63" "data_out_gpio: 41|63"
        "clock_gpio: 47|23" "bit_clock_gpio: 42|46")
    string(REPLACE "|" ";" fields "${pair}")
    list(GET fields 0 source)
    list(GET fields 1 pin)
    string(REGEX REPLACE ": .*" ": ${pin}" replacement "${source}")
    string(REPLACE "${source}" "${replacement}" changed "${original}")
    check_profile("${replacement}" "${changed}" reject)
endforeach()
file(REMOVE "${input}" "${output}")

# End of file.
