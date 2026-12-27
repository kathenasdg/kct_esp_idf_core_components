///
/// @file kct_esp_microcontrollers_esp_now_disabled_test.c
///
/// @brief Verify disabled ESP-NOW snapshots and state descriptions.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <string.h>

#include "kct_unit_test_check.h"
#include "kct_esp_microcontrollers.h"

/// @brief Verify disabled ESP-NOW snapshots and state descriptions.
static void test_disabled_esp_now_snapshot(void)
{
    kct_esp_microcontrollers_esp_now_snapshot snapshot;

    // Fill the snapshot with non-zero bytes to verify that it is overwritten.
    memset(&snapshot, 0xff, sizeof(snapshot));
    kct_unit_test_check(ESP_ERR_INVALID_ARG == kct_esp_microcontrollers_inspect_esp_now(NULL), __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_esp_microcontrollers_inspect_esp_now(&snapshot), __FILE__, __LINE__);
    kct_unit_test_check(KCT_ESP_MICROCONTROLLERS_ESP_NOW_DISABLED == snapshot.state, __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == snapshot.error, __FILE__, __LINE__);
    kct_unit_test_check(0 == snapshot.peer_count, __FILE__, __LINE__);
    kct_unit_test_check(strcmp("ESP-NOW ready",
        kct_esp_microcontrollers_describe_esp_now(KCT_ESP_MICROCONTROLLERS_ESP_NOW_ACTIVE)) == 0,
        __FILE__, __LINE__);
    kct_unit_test_check(strcmp("Unknown",
        kct_esp_microcontrollers_describe_esp_now((kct_esp_microcontrollers_esp_now_state)999)) ==
            0,
        __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_disabled_esp_now_snapshot();
    return 0;
}

// End of file.
