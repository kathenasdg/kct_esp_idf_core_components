///
/// @file kct_unit_test_check.h
///
/// @brief Always-active assertions for the native component tests.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// @brief Stop the executable and report the source location on failure.
/// @details This check remains active when NDEBUG is defined.
static inline void kct_unit_test_check(bool condition, const char *file_name, int line_number)
{
    if(!condition)
    {
        fprintf(stderr, "%s:%d: unit test check failed\n", file_name, line_number);
        exit(EXIT_FAILURE);
    }
}

// End of file.
