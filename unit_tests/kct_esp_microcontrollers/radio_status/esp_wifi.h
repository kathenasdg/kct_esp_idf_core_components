/// @file esp_wifi.h
/// @brief Host Wi-Fi state queries for the radio status test.
/// License: GPL-3.0-or-later

#pragma once

#include <stdint.h>
#include "esp_err.h"

typedef enum { WIFI_MODE_NULL, WIFI_MODE_STA } wifi_mode_t;
typedef enum { WIFI_SECOND_CHAN_NONE } wifi_second_chan_t;
enum { ESP_ERR_WIFI_NOT_INIT = 301, ESP_ERR_WIFI_NOT_STARTED = 302 };

esp_err_t esp_wifi_get_mode(wifi_mode_t *mode);
esp_err_t esp_wifi_get_home_channel(uint8_t *channel, wifi_second_chan_t *secondary);

// End of file.
