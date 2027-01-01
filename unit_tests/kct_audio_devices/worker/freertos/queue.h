///
/// @file queue.h
///
/// @brief Host queue and task ABI used only by the threaded audio worker test.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include "freertos/FreeRTOS.h"

enum
{
    pdPASS = pdTRUE,
    configNUMBER_OF_CORES = 2,
    tskNO_AFFINITY = 0x7fffffff
};

typedef struct kct_mock_queue *QueueHandle_t;
QueueHandle_t xQueueCreate(size_t capacity, size_t bytes);
int xQueueReceive(QueueHandle_t queue, void *item, TickType_t wait);
int xQueueSend(QueueHandle_t queue, const void *item, TickType_t wait);
void vQueueDelete(QueueHandle_t queue);
int xTaskCreatePinnedToCore(void (*entry)(void *), const char *name, unsigned stack, void *argument,
    unsigned priority, TaskHandle_t *handle, BaseType_t core);
void vTaskDelete(TaskHandle_t handle);

// End of file.
