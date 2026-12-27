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

typedef struct
{
    uint32_t requested[2];
    unsigned int calls;
    unsigned int failures;
    bool used_calloc;
    size_t requested_bytes;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture;
    return &fixture;
}

static void *allocate(size_t count, size_t size, uint32_t capabilities, bool clear)
{
    kct_test_fixture *mock = kct_get_fixture();
    if(mock->calls < 2u)
        mock->requested[mock->calls] = capabilities;
    mock->calls++;
    mock->used_calloc = clear;
    mock->requested_bytes = count * size;
    if(mock->calls <= mock->failures)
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
    kct_test_fixture *mock = kct_get_fixture();
    mock->calls = 0u;
    mock->failures = fail_count;
    mock->used_calloc = false;
    mock->requested_bytes = 0u;
    memset(mock->requested, 0, sizeof(mock->requested));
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
    kct_test_fixture *mock = kct_get_fixture();
    reset(0u);
    uint8_t *buffer = kct_cpu_memory_allocate(4u, 8u, true, true);
    kct_unit_test_check(buffer != NULL, __FILE__, __LINE__);
    kct_unit_test_check(
        mock->calls == 1u && mock->requested[0] == (MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT), __FILE__, __LINE__);
    kct_unit_test_check(mock->used_calloc && mock->requested_bytes == 32u, __FILE__, __LINE__);
    for(size_t i = 0u; i < 32u; i++)
        kct_unit_test_check(buffer[i] == 0u, __FILE__, __LINE__);
    free(buffer);

    reset(1u);
    buffer = kct_cpu_memory_allocate(3u, 16u, true, true);
    kct_unit_test_check(buffer != NULL, __FILE__, __LINE__);
    kct_unit_test_check(
        mock->calls == 2u && mock->requested[0] == (MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT), __FILE__, __LINE__);
    kct_unit_test_check(mock->requested[1] == (MALLOC_CAP_DEFAULT | MALLOC_CAP_8BIT), __FILE__, __LINE__);
    kct_unit_test_check(mock->used_calloc && mock->requested_bytes == 48u, __FILE__, __LINE__);
    for(size_t i = 0u; i < 48u; i++)
        kct_unit_test_check(buffer[i] == 0u, __FILE__, __LINE__);
    free(buffer);

    reset(0u);
    buffer = kct_cpu_memory_allocate(1u, 128u, false, false);
    kct_unit_test_check(buffer != NULL, __FILE__, __LINE__);
    kct_unit_test_check(
        mock->calls == 1u && mock->requested[0] == (MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT), __FILE__, __LINE__);
    kct_unit_test_check(!mock->used_calloc && mock->requested_bytes == 128u, __FILE__, __LINE__);
    free(buffer);

    reset(1u);
    buffer = kct_cpu_memory_allocate(1u, 64u, false, false);
    kct_unit_test_check(buffer != NULL && mock->calls == 2u, __FILE__, __LINE__);
    kct_unit_test_check(mock->requested[1] == (MALLOC_CAP_DEFAULT | MALLOC_CAP_8BIT), __FILE__, __LINE__);
    kct_unit_test_check(!mock->used_calloc && mock->requested_bytes == 64u, __FILE__, __LINE__);
    free(buffer);

    reset(2u);
    expect_allocation_failure(kct_cpu_memory_allocate(1u, 64u, true, false));
    kct_unit_test_check(mock->calls == 2u, __FILE__, __LINE__);
    reset(0u);
    expect_allocation_failure(kct_cpu_memory_allocate(SIZE_MAX, 2u, true, true));
    expect_allocation_failure(kct_cpu_memory_allocate(0u, 1u, true, false));
    expect_allocation_failure(kct_cpu_memory_allocate(1u, 0u, true, true));
    kct_unit_test_check(mock->calls == 0u, __FILE__, __LINE__);
    return 0;
}

// End of file.
