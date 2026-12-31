///
/// @file esp_heap_caps.h
///
/// @brief Declare mock heap capabilities and allocation functions for native memory tests.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include <stddef.h>
#include <stdint.h>

// Distinct fixture bits; these are not ESP-IDF's numeric values.
enum
{
    MALLOC_CAP_8BIT = 1u,
    MALLOC_CAP_SPIRAM = 2u,
    MALLOC_CAP_INTERNAL = 4u,
    MALLOC_CAP_DEFAULT = 8u,
    MALLOC_CAP_DMA = 16u
};

size_t heap_caps_get_total_size(uint32_t capabilities);

size_t heap_caps_get_minimum_free_size(uint32_t capabilities);

size_t heap_caps_get_free_size(uint32_t capabilities);

size_t heap_caps_get_largest_free_block(uint32_t capabilities);

void *heap_caps_malloc(size_t size, uint32_t capabilities);

void *heap_caps_calloc(size_t count, size_t size, uint32_t capabilities);

void heap_caps_free(void *pointer);

// End of file.
