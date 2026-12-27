///
/// @file kct_esp_microcontrollers_cpu_memory_test.c
///
/// @brief Test heap capability selection, allocation fallback, zero-initialisation and failure handling.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <stdlib.h>
#include <string.h>

#include "kct_cpu_memory.h"
#include "kct_unit_test_check.h"

static uint32_t requested[2];
static unsigned int calls;
static unsigned int failures;
static bool used_calloc;
static size_t requested_bytes;

static void *allocate(size_t count, size_t size, uint32_t capabilities, bool clear)
{
    if(calls < 2u)
        requested[calls] = capabilities;
    calls++;
    used_calloc = clear;
    requested_bytes = count * size;
    if(calls <= failures)
        return NULL;
    return clear ? calloc(count, size) : malloc(count * size);
}

void *heap_caps_malloc(size_t size, uint32_t capabilities)
{
    return allocate(1u, size, capabilities, false);
}

void *heap_caps_calloc(size_t count, size_t size, uint32_t capabilities)
{
    return allocate(count, size, capabilities, true);
}

static void reset(unsigned int fail_count)
{
    calls = 0u;
    failures = fail_count;
    used_calloc = false;
    requested_bytes = 0u;
    memset(requested, 0, sizeof(requested));
}

/// @brief Report unexpected success without leaking the returned allocation on the failing path.
static void expect_allocation_failure(void *buffer)
{
    if(buffer != NULL)
    {
        free(buffer);
        kct_unit_test_check(false, __FILE__, __LINE__);
    }
}

int main(void)
{
    reset(0u);
    uint8_t *buffer = kct_cpu_memory_allocate(4u, 8u, true, true);
    kct_unit_test_check(buffer != NULL, __FILE__, __LINE__);
    kct_unit_test_check(calls == 1u && requested[0] == (MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT), __FILE__, __LINE__);
    kct_unit_test_check(used_calloc && requested_bytes == 32u, __FILE__, __LINE__);
    for(size_t i = 0u; i < 32u; i++)
        kct_unit_test_check(buffer[i] == 0u, __FILE__, __LINE__);
    free(buffer);

    reset(1u);
    buffer = kct_cpu_memory_allocate(3u, 16u, true, true);
    kct_unit_test_check(buffer != NULL, __FILE__, __LINE__);
    kct_unit_test_check(calls == 2u && requested[0] == (MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT), __FILE__, __LINE__);
    kct_unit_test_check(requested[1] == (MALLOC_CAP_DEFAULT | MALLOC_CAP_8BIT), __FILE__, __LINE__);
    kct_unit_test_check(used_calloc && requested_bytes == 48u, __FILE__, __LINE__);
    for(size_t i = 0u; i < 48u; i++)
        kct_unit_test_check(buffer[i] == 0u, __FILE__, __LINE__);
    free(buffer);

    reset(0u);
    buffer = kct_cpu_memory_allocate(1u, 128u, false, false);
    kct_unit_test_check(buffer != NULL, __FILE__, __LINE__);
    kct_unit_test_check(calls == 1u && requested[0] == (MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT), __FILE__, __LINE__);
    kct_unit_test_check(!used_calloc && requested_bytes == 128u, __FILE__, __LINE__);
    free(buffer);

    reset(1u);
    buffer = kct_cpu_memory_allocate(1u, 64u, false, false);
    kct_unit_test_check(buffer != NULL && calls == 2u, __FILE__, __LINE__);
    kct_unit_test_check(requested[1] == (MALLOC_CAP_DEFAULT | MALLOC_CAP_8BIT), __FILE__, __LINE__);
    kct_unit_test_check(!used_calloc && requested_bytes == 64u, __FILE__, __LINE__);
    free(buffer);

    reset(2u);
    expect_allocation_failure(kct_cpu_memory_allocate(1u, 64u, true, false));
    kct_unit_test_check(calls == 2u, __FILE__, __LINE__);
    reset(0u);
    expect_allocation_failure(kct_cpu_memory_allocate(SIZE_MAX, 2u, true, true));
    expect_allocation_failure(kct_cpu_memory_allocate(0u, 1u, true, false));
    expect_allocation_failure(kct_cpu_memory_allocate(1u, 0u, true, true));
    kct_unit_test_check(calls == 0u, __FILE__, __LINE__);
    return 0;
}

// End of file.
