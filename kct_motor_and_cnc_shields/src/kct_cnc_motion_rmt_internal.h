///
/// @file kct_cnc_motion_rmt_internal.h
///
/// @brief Shared RMT lifetime management.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later

#pragma once

#include "kct_cnc_motion.h"

esp_err_t kct_cnc_motion_hardware_release(kct_cnc_motion *motion);

// End of file.
