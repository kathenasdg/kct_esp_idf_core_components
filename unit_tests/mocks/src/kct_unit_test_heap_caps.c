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
