///
/// @file semphr.h
///
/// @brief Host-only semaphore interface.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

// Test fixture only. Do not include this header in firmware builds.

#pragma once

#include "freertos/FreeRTOS.h"

SemaphoreHandle_t xSemaphoreCreateRecursiveMutex(void);

int xSemaphoreTakeRecursive(SemaphoreHandle_t mutex, TickType_t ticks);

int xSemaphoreGiveRecursive(SemaphoreHandle_t mutex);

SemaphoreHandle_t xSemaphoreCreateBinary(void);

SemaphoreHandle_t xSemaphoreCreateBinaryStatic(StaticSemaphore_t *storage);

int xSemaphoreTake(SemaphoreHandle_t semaphore, TickType_t ticks);

int xSemaphoreGive(SemaphoreHandle_t semaphore);

BaseType_t xSemaphoreGiveFromISR(SemaphoreHandle_t semaphore, BaseType_t *woken);

void vSemaphoreDelete(SemaphoreHandle_t mutex);

// End of file.
