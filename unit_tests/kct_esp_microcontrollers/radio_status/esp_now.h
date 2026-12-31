/// @file esp_now.h
/// @brief Host ESP-NOW state queries for the radio status test.
/// License: GPL-3.0-or-later

#pragma once

#include "esp_err.h"

enum { ESP_ERR_ESPNOW_NOT_INIT = 303 };

typedef struct
{
    int total_num;
} esp_now_peer_num_t;

esp_err_t esp_now_get_peer_num(esp_now_peer_num_t *peers);

// End of file.
