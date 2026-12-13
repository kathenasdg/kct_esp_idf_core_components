///
/// @file kct_resource_configuration.h
///
/// @brief Host-only resource configuration fixture.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

// Test fixture only. Do not include this header in firmware builds.

#pragma once

// Host fixture only; the firmware generates its own header.
enum
{
    KCT_MOTION_DEFAULT_QUEUE_CAPACITY = 8
};

#ifdef KCT_TEST_MOTION_PSRAM_FIRST
    enum
    {
        KCT_MOTION_PSRAM_FIRST = 1
    };
#else
    enum
    {
        KCT_MOTION_PSRAM_FIRST = 0
    };
#endif

// End of file.
