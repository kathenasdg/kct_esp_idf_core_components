///
/// @file kct_framework_version_version_test.c
///
/// @brief Validate the typed and formatted framework version.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "kct_framework_version.h"

int main(void)
{
    const kct_framework_version version = kct_framework_version_get();

    assert(version.year > 0u);
    assert(version.month >= 1u && version.month <= 12u);
    assert(version.day >= 1u && version.day <= 31u);

    char expected_number[80];
    int length = snprintf(expected_number, sizeof(expected_number), "%u.%u.%u.%u.%u",
        version.year, version.month, version.day, version.development_version,
        (unsigned int)version.supported_version);
    assert(length > 0 && (size_t)length < sizeof(expected_number));

    char number[80];
    assert(kct_framework_version_format_number(number, sizeof(number)) == length);
    assert(strcmp(number, expected_number) == 0);
    assert(kct_framework_version_format_number(NULL, 0u) == length);

    char expected_name[112];
    length = snprintf(expected_name, sizeof(expected_name), "KCT Framework by Phil Wyett: %s", number);
    assert(length > 0 && (size_t)length < sizeof(expected_name));

    char name[112];
    assert(kct_framework_version_format_name(name, sizeof(name)) == length);
    assert(strcmp(name, expected_name) == 0);
    assert(kct_framework_version_format_name(NULL, 0u) == length);

    // Check snprintf-style truncation and argument handling.
    char short_name[4] = {'x', 'x', 'x', 'x'};
    assert(kct_framework_version_format_name(short_name, sizeof(short_name)) == length);
    assert(strcmp(short_name, "KCT") == 0);

    char empty[1] = {'x'};
    assert(kct_framework_version_format_name(empty, sizeof(empty)) == length);
    assert(empty[0] == '\0');
    assert(kct_framework_version_format_name(NULL, 1u) < 0);

    char untouched = 'x';
    assert(kct_framework_version_format_name(&untouched, 0u) == length);
    assert(untouched == 'x');

    puts(name);

    return 0;
}

// End of file.
