///
/// @file kct_storage_controllers_file_common_test.c
///
/// @brief Shared bounded filesystem operations for mounted volumes.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <string.h>

#include "kct_unit_test_check.h"
#include "kct_storage_controllers_file_common.h"

int main(void)
{
    // Use a test-specific file in the writable test directory, never overwrite existing data.
    const char *test_path = "kct_storage_file_common_test.tmp";
    char path[16];
    kct_unit_test_check(kct_storage_controllers_file_make_path("/sd", "file.txt", path, sizeof(path)) == ESP_OK &&
            strcmp(path, "/sd/file.txt") == 0,
        __FILE__, __LINE__);
    const char *invalid[] = {"", ".hidden", "../bad", "a/b", "a b", NULL};
    for(size_t i = 0u; i < sizeof(invalid) / sizeof(invalid[0]); i++)
    {
        kct_unit_test_check(kct_storage_controllers_file_make_path("/sd", invalid[i], path, sizeof(path)) ==
                ESP_ERR_INVALID_ARG,
            __FILE__, __LINE__);
    }
    kct_unit_test_check(kct_storage_controllers_file_make_path("/sd", "file.txt", path, 5u) == ESP_ERR_INVALID_SIZE,
        __FILE__, __LINE__);

    for(unsigned strict = 0u; strict < 2u; strict++)
    {
        for(size_t length = 0u; length < 5u; length++)
        {
            FILE *file = fopen(test_path, "w+bx");
            kct_unit_test_check(file != NULL, __FILE__, __LINE__);
            kct_unit_test_check(fwrite("abcd", 1u, length, file) == length, __FILE__, __LINE__);
            rewind(file);
            char contents[4] = {0};
            esp_err_t result = kct_storage_controllers_file_read_text(file, contents, sizeof(contents), strict);
            kct_unit_test_check(result == (length < sizeof(contents) ? ESP_OK : ESP_ERR_INVALID_SIZE), __FILE__,
                __LINE__);
            kct_unit_test_check(strlen(contents) == (length < sizeof(contents) ? length : 0u), __FILE__, __LINE__);
            kct_unit_test_check(remove(test_path) == 0, __FILE__, __LINE__);
        }

        FILE *file = fopen(test_path, "w+bx");
        kct_unit_test_check(file != NULL, __FILE__, __LINE__);
        kct_unit_test_check(kct_storage_controllers_file_write_text(file, "text", 4u, strict) == ESP_OK, __FILE__,
            __LINE__);
        kct_unit_test_check(remove(test_path) == 0, __FILE__, __LINE__);
    }

    // Zero capacity must not underflow, and invalid arguments must still consume the FILE.
    char sentinel = 'x';
    FILE *file = fopen(test_path, "w+bx");
    kct_unit_test_check(file != NULL, __FILE__, __LINE__);
    kct_unit_test_check(fputs("abcd", file) >= 0, __FILE__, __LINE__);
    rewind(file);
    kct_unit_test_check(kct_storage_controllers_file_read_text(file, &sentinel, 0u, true) == ESP_ERR_INVALID_ARG &&
            sentinel == 'x',
        __FILE__, __LINE__);
    kct_unit_test_check(remove(test_path) == 0, __FILE__, __LINE__);
    file = fopen(test_path, "w+bx");
    kct_unit_test_check(file != NULL, __FILE__, __LINE__);
    kct_unit_test_check(kct_storage_controllers_file_read_text(file, NULL, 1u, false) == ESP_ERR_INVALID_ARG, __FILE__,
        __LINE__);
    kct_unit_test_check(remove(test_path) == 0, __FILE__, __LINE__);
    kct_unit_test_check(kct_storage_controllers_file_read_text(NULL, &sentinel, 1u, false) == ESP_ERR_INVALID_ARG,
        __FILE__, __LINE__);
    file = fopen(test_path, "w+bx");
    kct_unit_test_check(file != NULL, __FILE__, __LINE__);
    kct_unit_test_check(kct_storage_controllers_file_write_text(file, NULL, 1u, false) == ESP_ERR_INVALID_ARG, __FILE__,
        __LINE__);
    kct_unit_test_check(remove(test_path) == 0, __FILE__, __LINE__);
    file = fopen(test_path, "w+bx");
    kct_unit_test_check(file != NULL, __FILE__, __LINE__);
    kct_unit_test_check(kct_storage_controllers_file_write_text(file, NULL, 0u, true) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(remove(test_path) == 0, __FILE__, __LINE__);
    kct_unit_test_check(kct_storage_controllers_file_write_text(NULL, "x", 1u, true) == ESP_ERR_INVALID_ARG, __FILE__,
        __LINE__);

    return EXIT_SUCCESS;
}

// End of file.
