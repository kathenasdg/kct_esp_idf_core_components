///
/// @file kct_cpu_memory.h
///
/// @brief Allocate task-owned data using a preferred memory capability and ordinary-heap fallback.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_heap_caps.h"

// For task-owned data only. Never use this for DMA or cache-disabled code.
static inline void *kct_cpu_memory_allocate(size_t count, size_t size,
    bool psram_first, bool clear)
{
    if(count == 0u || size == 0u || count > SIZE_MAX / size)
    {
        return NULL;
    }

    const uint32_t preferred = MALLOC_CAP_8BIT | (psram_first
        ? MALLOC_CAP_SPIRAM : MALLOC_CAP_INTERNAL);
    // The default heap excludes memory reserved for internal-only requests.
    const uint32_t fallback = MALLOC_CAP_DEFAULT | MALLOC_CAP_8BIT;
    void *buffer = clear ? heap_caps_calloc(count, size, preferred) :
        heap_caps_malloc(count * size, preferred);
    if(buffer == NULL)
    {
        buffer = clear ? heap_caps_calloc(count, size, fallback) :
            heap_caps_malloc(count * size, fallback);
    }

    return buffer;
}

// End of file.
