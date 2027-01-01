///
/// @file kct_task_configuration.h
///
/// @brief Resolve FreeRTOS task core affinity, falling back to no affinity when the requested core is unavailable.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "kct_resource_configuration.h"

// Use no core affinity if no core is requested or the requested core is unavailable.
static inline BaseType_t kct_task_configuration_resolve_core(BaseType_t core)
{
    return (core >= 0 && core < configNUMBER_OF_CORES) ? core : tskNO_AFFINITY;
}

/// @brief Place background work on the selected core when the scheduler supports it.
static inline BaseType_t kct_task_configuration_background_core(void)
{
    return kct_task_configuration_resolve_core(KCT_BACKGROUND_TASK_CORE);
}

// End of file.
