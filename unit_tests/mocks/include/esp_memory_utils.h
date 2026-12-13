///
/// @file esp_memory_utils.h
///
/// @brief Host-only DMA address check.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include <stdbool.h>

bool esp_ptr_dma_capable(const void *pointer);

// End of file.
