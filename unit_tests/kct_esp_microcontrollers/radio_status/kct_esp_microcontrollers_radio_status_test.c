/// @file kct_esp_microcontrollers_radio_status_test.c
/// @brief Model an active Wi-Fi and BLE device without Classic Bluetooth.
/// License: GPL-3.0-or-later

#include "esp_bt.h"
#include "esp_now.h"
#include "esp_wifi.h"
#include "kct_esp_microcontrollers.h"
#include "kct_unit_test_check.h"

void esp_chip_info(esp_chip_info_t *chip)
{
    chip->features = CHIP_FEATURE_WIFI_BGN | CHIP_FEATURE_BLE;
}

esp_bt_controller_status_t esp_bt_controller_get_status(void)
{
    return ESP_BT_CONTROLLER_STATUS_ENABLED;
}

esp_err_t esp_wifi_get_mode(wifi_mode_t *mode)
{
    *mode = WIFI_MODE_STA;
    return ESP_OK;
}

esp_err_t esp_wifi_get_home_channel(uint8_t *channel, wifi_second_chan_t *secondary)
{
    *channel = 6u;
    *secondary = WIFI_SECOND_CHAN_NONE;
    return ESP_OK;
}

esp_err_t esp_now_get_peer_num(esp_now_peer_num_t *peers)
{
    peers->total_num = 2;
    return ESP_OK;
}

int main(void)
{
    kct_esp_microcontrollers_wireless_information radio = {0};
    kct_esp_microcontrollers_esp_now_snapshot snapshot = {0};
    kct_unit_test_check(kct_esp_microcontrollers_check_wifi(&radio) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(radio.status == KCT_ESP_MICROCONTROLLERS_WIRELESS_CONTROLLER_ENABLED, __FILE__, __LINE__);
    kct_unit_test_check(kct_esp_microcontrollers_check_bluetooth_ble(&radio) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(radio.status == KCT_ESP_MICROCONTROLLERS_WIRELESS_CONTROLLER_ENABLED, __FILE__, __LINE__);
    kct_unit_test_check(kct_esp_microcontrollers_check_bluetooth_classic(&radio) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(radio.status == KCT_ESP_MICROCONTROLLERS_WIRELESS_NO_HARDWARE, __FILE__, __LINE__);
    kct_unit_test_check(kct_esp_microcontrollers_inspect_esp_now(&snapshot) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(snapshot.state == KCT_ESP_MICROCONTROLLERS_ESP_NOW_ACTIVE && snapshot.peer_count == 2,
        __FILE__, __LINE__);
    return EXIT_SUCCESS;
}

// End of file.
