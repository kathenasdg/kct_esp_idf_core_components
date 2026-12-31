# Exercise the real component configuration before any ESP-IDF compiler is needed.
cmake_minimum_required(VERSION 3.16)
set(root "${CMAKE_CURRENT_BINARY_DIR}/device_selection")
file(MAKE_DIRECTORY "${root}")
file(WRITE "${root}/CMakeLists.txt" [=[
cmake_minimum_required(VERSION 3.16)
project(device_selection NONE)
macro(idf_component_register)
    set(arguments "${ARGN}")
    list(FIND arguments "${CMAKE_CURRENT_BINARY_DIR}/kct_device_${KCT_DEVICE_PROFILE}.c" source_index)
    if(source_index EQUAL -1 OR NOT EXISTS "${component}/devices/${KCT_DEVICE_PROFILE}.yaml")
        message(FATAL_ERROR "Incorrect device source")
    endif()
    return()
endmacro()
add_subdirectory("${component}" device)
]=])

function(check_selection name expected)
    execute_process(COMMAND "${CMAKE_COMMAND}" -S "${root}" -B "${root}/${name}"
        "-Dcomponent=${component}" -UKCT_DEVICE_PROFILE ${ARGN}
        RESULT_VARIABLE result ERROR_VARIABLE diagnostic)
    if(expected STREQUAL "valid")
        if(NOT result EQUAL 0)
            message(FATAL_ERROR "${name} failed. ${diagnostic}")
        endif()
    elseif(result EQUAL 0 OR NOT diagnostic MATCHES "${expected}")
        message(FATAL_ERROR "${name} did not fail as expected. ${diagnostic}")
    endif()
endfunction()

check_selection(missing "KCT_DEVICE_PROFILE is required")
check_selection(empty "KCT_DEVICE_PROFILE is required" -DKCT_DEVICE_PROFILE=)
check_selection(unknown "Unknown KCT_DEVICE_PROFILE" -DKCT_DEVICE_PROFILE=missing)
check_selection(template valid -DKCT_DEVICE_PROFILE=generic)
check_selection(board valid -DKCT_DEVICE_PROFILE=guition_jc4827w543c)

# End of file.
