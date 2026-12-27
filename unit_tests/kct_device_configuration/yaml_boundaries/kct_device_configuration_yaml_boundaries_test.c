///
/// @file kct_device_configuration_yaml_boundaries_test.c
///
/// @brief Verify malformed scalar, list, descriptor and reader inputs.
///
/// License: GPL-3.0-or-later
///

#include <limits.h>

#include "kct_unit_test_check.h"
#include "kct_device_configuration_yaml_common.h"

int main(void)
{
    int value = 42;
    kct_unit_test_check(
        kct_device_configuration_yaml_parse_integer(" 123 ", &value, LONG_MIN, LONG_MAX) && value == 123, __FILE__,
        __LINE__);
    kct_unit_test_check(
        !kct_device_configuration_yaml_parse_integer("123x", &value, LONG_MIN, LONG_MAX), __FILE__, __LINE__);
    kct_unit_test_check(
        !kct_device_configuration_yaml_parse_integer("999999999999999999999", &value, LONG_MIN, LONG_MAX), __FILE__,
        __LINE__);
    if(LONG_MAX > INT_MAX)
    {
        char number[32];
        kct_unit_test_check(snprintf(number, sizeof(number), "%ld", LONG_MAX) > 0, __FILE__, __LINE__);
        kct_unit_test_check(
            !kct_device_configuration_yaml_parse_integer(number, &value, LONG_MIN, LONG_MAX), __FILE__, __LINE__);
    }
    kct_unit_test_check(value == 123, __FILE__, __LINE__);

    int list[3] = {0, 0, 42};
    kct_unit_test_check(
        kct_device_configuration_yaml_parse_integer_list("[1,-2]", list, 2u, -9, 9), __FILE__, __LINE__);
    kct_unit_test_check(list[0] == 1 && list[1] == -2 && list[2] == 42, __FILE__, __LINE__);
    kct_unit_test_check(
        kct_device_configuration_yaml_parse_integer_list("[1,-2,]", list, 2u, -9, 9), __FILE__, __LINE__);
    kct_unit_test_check(list[2] == 42, __FILE__, __LINE__);
    const char *invalid[] =
    {
        "[1,,2]", "[1,2,3]", "[1]",
        "[1,2", "[1,2]x", "[10,2]"};
    for(size_t index = 0u; index < sizeof(invalid) / sizeof(invalid[0]); index++)
    {
        kct_unit_test_check(
            !kct_device_configuration_yaml_parse_integer_list(invalid[index], list, 2u, -9, 9), __FILE__, __LINE__);
        kct_unit_test_check(list[2] == 42, __FILE__, __LINE__);
    }

    char scalar[4] = {0};
    kct_unit_test_check(kct_device_configuration_yaml_copy_scalar(scalar, sizeof(scalar), "'abc'"), __FILE__, __LINE__);
    kct_unit_test_check(strcmp(scalar, "abc") == 0, __FILE__, __LINE__);
    kct_unit_test_check(!kct_device_configuration_yaml_copy_scalar(scalar, sizeof(scalar), "abcd"), __FILE__, __LINE__);
    kct_unit_test_check(!kct_device_configuration_yaml_copy_scalar(scalar, sizeof(scalar), "'abc"), __FILE__, __LINE__);
    kct_unit_test_check(strcmp(scalar, "abc") == 0, __FILE__, __LINE__);

    kct_device_configuration_yaml_field field =
    {
        "section", "key", 63u, KCT_YAML_INTEGER,
        0u, 1u, -9, 9
    };
    uint64_t seen = 0u;
    kct_unit_test_check(
        kct_device_configuration_yaml_assign_field(&value, &seen, &field, 1u, "section", "key", "7", false), __FILE__,
        __LINE__);
    kct_unit_test_check(seen == (UINT64_C(1) << 63u) && value == 7, __FILE__, __LINE__);
    kct_unit_test_check(
        !kct_device_configuration_yaml_assign_field(&value, &seen, &field, 1u, "section", "key", "8", false), __FILE__,
        __LINE__);
    field.field = 64u;
    seen = 0u;
    kct_unit_test_check(
        !kct_device_configuration_yaml_assign_field(&value, &seen, &field, 1u, "section", "key", "8", false), __FILE__,
        __LINE__);
    kct_unit_test_check(seen == 0u && value == 7, __FILE__, __LINE__);
    kct_unit_test_check(
        !kct_device_configuration_yaml_assign_field(NULL, &seen, &field, 1u, "section", "key", "8", false), __FILE__,
        __LINE__);

    // A NULL callback must fail and close the owned FILE rather than call a null function pointer.
    const char *path = "kct_yaml_boundaries_test.tmp";
    FILE *file = fopen(path, "w+bx");
    kct_unit_test_check(file != NULL && fputs("section:\n  key: 7\n", file) >= 0, __FILE__, __LINE__);
    kct_unit_test_check(fclose(file) == 0, __FILE__, __LINE__);
    kct_device_configuration_yaml_reader reader = {0};
    kct_unit_test_check(kct_device_configuration_yaml_open(&reader, path, 32u), __FILE__, __LINE__);
    kct_unit_test_check(!kct_device_configuration_yaml_read_fields(&reader, &value, NULL), __FILE__, __LINE__);
    kct_unit_test_check(reader.input == NULL, __FILE__, __LINE__);
    kct_unit_test_check(remove(path) == 0, __FILE__, __LINE__);

    return EXIT_SUCCESS;
}

// End of file.
