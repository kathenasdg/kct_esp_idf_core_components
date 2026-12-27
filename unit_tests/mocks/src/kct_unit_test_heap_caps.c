///
/// @file kct_unit_test_heap_caps.c
///
/// @brief Host substitutes for ESP-IDF capability-aware heap allocation.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
/// License: GPL-3.0-or-later
///

// SPDX-License-Identifier: GPL-3.0-or-later

#include <stdlib.h>

#include "esp_heap_caps.h"

// The host has no separate PSRAM heap. Exercise the normal fallback path.
void *heap_caps_malloc(size_t size, uint32_t capabilities)
{
    return (capabilities & MALLOC_CAP_SPIRAM) != 0u ? NULL : malloc(size);
}

void *heap_caps_calloc(size_t count, size_t size, uint32_t capabilities)
{
    return (capabilities & MALLOC_CAP_SPIRAM) != 0u ? NULL : calloc(count, size);
}

void heap_caps_free(void *pointer)
{
    free(pointer);
}

// End of file.
