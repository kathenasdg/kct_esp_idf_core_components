///
/// @file kct_device_configuration_yaml_boundaries_test.c
/// @brief Verify malformed scalar, list, descriptor and reader inputs.
/// License: GPL-3.0-or-later
///

#include <limits.h>

#include "kct_unit_test_check.h"
#include "kct_device_configuration_yaml_common.h"

#define CHECK(condition) kct_unit_test_check((condition), __FILE__, __LINE__)

int main(void)
{
    int value = 42;
    CHECK(kct_device_configuration_yaml_parse_integer(" 123 ", &value, LONG_MIN, LONG_MAX) &&
        value == 123);
    CHECK(!kct_device_configuration_yaml_parse_integer("123x", &value, LONG_MIN, LONG_MAX));
    CHECK(!kct_device_configuration_yaml_parse_integer("999999999999999999999", &value,
        LONG_MIN, LONG_MAX));
    if(LONG_MAX > INT_MAX)
    {
        char number[32];
        CHECK(snprintf(number, sizeof(number), "%ld", LONG_MAX) > 0);
        CHECK(!kct_device_configuration_yaml_parse_integer(number, &value, LONG_MIN, LONG_MAX));
    }
    CHECK(value == 123);

    int list[3] = {0, 0, 42};
    CHECK(kct_device_configuration_yaml_parse_integer_list("[1,-2]", list, 2u, -9, 9));
    CHECK(list[0] == 1 && list[1] == -2 && list[2] == 42);
    CHECK(kct_device_configuration_yaml_parse_integer_list("[1,-2,]", list, 2u, -9, 9));
    CHECK(list[2] == 42);
    const char *invalid[] = {"[1,,2]", "[1,2,3]", "[1]",
        "[1,2", "[1,2]x", "[10,2]"};
    for(size_t index = 0u; index < sizeof(invalid) / sizeof(invalid[0]); index++)
    {
        CHECK(!kct_device_configuration_yaml_parse_integer_list(invalid[index], list, 2u, -9, 9));
        CHECK(list[2] == 42);
    }

    char scalar[4] = {0};
    CHECK(kct_device_configuration_yaml_copy_scalar(scalar, sizeof(scalar), "'abc'"));
    CHECK(strcmp(scalar, "abc") == 0);
    CHECK(!kct_device_configuration_yaml_copy_scalar(scalar, sizeof(scalar), "abcd"));
    CHECK(!kct_device_configuration_yaml_copy_scalar(scalar, sizeof(scalar), "'abc"));
    CHECK(strcmp(scalar, "abc") == 0);

    kct_device_configuration_yaml_field field = {"section", "key", 63u, KCT_YAML_INTEGER,
        0u, 1u, -9, 9};
    uint64_t seen = 0u;
    CHECK(kct_device_configuration_yaml_assign_field(&value, &seen, &field, 1u,
        "section", "key", "7", false));
    CHECK(seen == (UINT64_C(1) << 63u) && value == 7);
    CHECK(!kct_device_configuration_yaml_assign_field(&value, &seen, &field, 1u,
        "section", "key", "8", false));
    field.field = 64u;
    seen = 0u;
    CHECK(!kct_device_configuration_yaml_assign_field(&value, &seen, &field, 1u,
        "section", "key", "8", false));
    CHECK(seen == 0u && value == 7);
    CHECK(!kct_device_configuration_yaml_assign_field(NULL, &seen, &field, 1u,
        "section", "key", "8", false));

    // A NULL callback must fail and close the owned FILE rather than call a null function pointer.
    const char *path = "kct_yaml_boundaries_test.tmp";
    FILE *file = fopen(path, "w+bx");
    CHECK(file != NULL && fputs("section:\n  key: 7\n", file) >= 0);
    CHECK(fclose(file) == 0);
    kct_device_configuration_yaml_reader reader = {0};
    CHECK(kct_device_configuration_yaml_open(&reader, path, 32u));
    CHECK(!kct_device_configuration_yaml_read_fields(&reader, &value, NULL));
    CHECK(reader.input == NULL);
    CHECK(remove(path) == 0);

    return EXIT_SUCCESS;
}

// End of file.
