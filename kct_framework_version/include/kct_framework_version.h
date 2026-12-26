///
/// @file kct_framework_version.h
///
/// @brief KCT Framework version information.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdint.h>

/// @brief Typed representation of the framework version.
typedef struct
{
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t development_version;
    bool supported_version;
} kct_framework_version;

/// @brief Return the current framework version.
/// @details Update only this initialiser when releasing a new version.
static inline kct_framework_version kct_framework_version_get(void)
{
    const kct_framework_version version =
    {
        2026u, // year
        12u,   // month
        26u,   // day
        1u,    // development_version
        false  // supported_version
    };

    return version;
}

/// @brief Format the current version into a caller-owned buffer.
/// @param buffer Destination for the NUL-terminated string.
/// @param capacity Destination capacity in bytes, including the terminator.
/// @param include_name Include the framework name before the numeric version.
/// @return Number of characters required, excluding the terminator, or a negative value on error.
/// @details As with snprintf(), a return value of at least capacity indicates truncation when
/// capacity is nonzero. Pass NULL and zero capacity to determine the required string length.
static inline int kct_framework_version_format(char *buffer, size_t capacity, bool include_name)
{
    if(buffer == NULL && capacity != 0u)
    {
        return -1;
    }

    const kct_framework_version version = kct_framework_version_get();

    return snprintf(buffer, capacity, "%s%u.%u.%u.%u.%u",
        include_name ? "KCT Framework by Phil Wyett: " : "",
        version.year, version.month, version.day, version.development_version,
        (uint8_t)version.supported_version);
}

/// @brief Format the numeric version as year.month.day.development_version.supported_version.
static inline int kct_framework_version_format_number(char *buffer, size_t capacity)
{
    return kct_framework_version_format(buffer, capacity, false);
}

/// @brief Format the complete framework name and version.
static inline int kct_framework_version_format_name(char *buffer, size_t capacity)
{
    return kct_framework_version_format(buffer, capacity, true);
}

// End of file.
