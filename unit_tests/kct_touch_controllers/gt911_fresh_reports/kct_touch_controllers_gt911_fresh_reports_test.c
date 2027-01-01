///
/// @file kct_touch_controllers_gt911_fresh_reports_test.c
///
/// @brief Test fresh GT911 reports, releases, I2C errors and transaction counts.
///
/// License: GPL-3.0-or-later
///

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "kct_touch_controllers.h"
#include "kct_device_configuration_display_with_mcu_devices.h"

typedef struct
{
    struct kct_mock_i2c_device mock_device;
    uint8_t report_status;
    unsigned probes;
    uint16_t addresses[2];
    unsigned reads, writes, fail_at;
    int expected_timeout;
    kct_device_configuration_profile profile;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture;
    return &fixture;
}

static void prepare(uint8_t status, unsigned failure, int timeout)
{
    kct_test_fixture *mock = kct_get_fixture();
    mock->report_status = status;
    mock->reads = mock->writes = 0;
    mock->fail_at = failure;
    mock->expected_timeout = timeout;
}

esp_err_t i2c_master_transmit_receive(i2c_master_dev_handle_t device, const uint8_t *address, size_t address_size,
    uint8_t *data, size_t size, int timeout)
{
    kct_test_fixture *mock = kct_get_fixture();
    assert(device == &mock->mock_device && address_size == 2 && address[0] == 0x81);
    assert(timeout == mock->expected_timeout);
    ++mock->reads;
    if(mock->reads == mock->fail_at)
    {
        return ESP_ERR_TIMEOUT;
    }

    if(address[1] == 0x4e)
    {
        assert(mock->reads == 1 && size == 1);
        data[0] = mock->report_status;
    }
    else
    {
        assert(address[1] == 0x4f && mock->reads == 2 && size > 0 && size <= 40 && size % 8 == 0);
        const uint8_t record[] = {3, 0x2c, 0x01, 0x90, 0x01, 0x20, 0x01, 0};
        for(size_t i = 0; i < size; i += sizeof(record))
        {
            memcpy(data + i, record, sizeof(record));
        }
    }

    return ESP_OK;
}

esp_err_t i2c_master_transmit(i2c_master_dev_handle_t device, const uint8_t *data, size_t size, int timeout)
{
    kct_test_fixture *mock = kct_get_fixture();
    assert(device == &mock->mock_device && size == 3 && data[0] == 0x81 && data[1] == 0x4e && data[2] == 0 &&
        timeout == mock->expected_timeout);
    ++mock->writes;
    return mock->reads + mock->writes == mock->fail_at ? ESP_ERR_TIMEOUT : ESP_OK;
}

/// @brief Simulate a GT911 on the alternate address and fixed-address controllers.
esp_err_t i2c_master_probe(i2c_master_bus_handle_t bus, uint16_t address, int timeout)
{
    kct_test_fixture *mock = kct_get_fixture();
    assert(bus != NULL && timeout == 100 && mock->probes < 2u);
    mock->addresses[mock->probes++] = address;
    return address == 0x5D ? ESP_ERR_NOT_SUPPORTED : ESP_OK;
}

esp_err_t i2c_master_bus_add_device(i2c_master_bus_handle_t bus, const i2c_device_config_t *configuration,
    i2c_master_dev_handle_t *device)
{
    (void)bus;
    (void)configuration;
    (void)device;
    return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t i2c_master_bus_rm_device(i2c_master_dev_handle_t device)
{
    (void)device;
    return ESP_ERR_NOT_SUPPORTED;
}

void vTaskDelay(TickType_t ticks)
{
    (void)ticks;
}

const kct_device_configuration_profile *kct_device_configuration_get_display_with_mcu_devices_build_profile(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    return &mock->profile;
}

static void test_profile_selection(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    mock->profile = (kct_device_configuration_profile)
    {
        .touch_runtime_supported = true, .touch_interface = "I2C",
        .touch_i2c_data_gpio_number = 10, .touch_i2c_clock_gpio_number = 11,
        .touch_i2c_clock_frequency_hertz = 100000u, .panel_width_pixels = 480u,
        .panel_height_pixels = 272u
    };

    const struct
    {
        const char *name;
        kct_device_configuration_touch_selection selection;
        kct_touch_controllers_controller controller;
        uint8_t address;
    } cases[] =
    {
        {
            "GT911", KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_GT911,
            KCT_TOUCH_CONTROLLERS_CONTROLLER_GT911, 0x14
        },
        {
            "FT6336U", KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_FT6336U,
            KCT_TOUCH_CONTROLLERS_CONTROLLER_FT6336U, 0x38
        },
        {
            "CST816S", KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_CST816S,
            KCT_TOUCH_CONTROLLERS_CONTROLLER_CST816S, 0x15
        },
        {
            "CST9220", KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_CST9220,
            KCT_TOUCH_CONTROLLERS_CONTROLLER_CST9220, 0x5a
        },
        {
            "GENERIC", KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_GENERIC,
            KCT_TOUCH_CONTROLLERS_CONTROLLER_GENERIC, 0x20
        }
    };

    kct_touch_controllers_build_configuration configuration;
    for(size_t index = 0u; index < sizeof(cases) / sizeof(cases[0]); index++)
    {
        mock->profile.touch_controller_name = cases[index].name;
        mock->profile.touch_selection = cases[index].selection;
        mock->profile.touch_i2c_address = cases[index].address;
        assert(kct_touch_controllers_get_build_configuration(&configuration) == ESP_OK);
        assert(configuration.controller == cases[index].controller);
        mock->profile.touch_selection = KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_AUTOMATIC;
        assert(kct_touch_controllers_get_build_configuration(&configuration) ==
            (index < 2u ? ESP_OK : ESP_ERR_NOT_SUPPORTED));
        mock->profile.touch_selection = cases[index].selection;
        mock->profile.touch_i2c_address = cases[index].controller == KCT_TOUCH_CONTROLLERS_CONTROLLER_GENERIC ?
            -1 : cases[index].address + 1;
        assert(kct_touch_controllers_get_build_configuration(&configuration) == ESP_ERR_NOT_SUPPORTED);

        struct kct_mock_i2c_bus bus = {0};
        uint8_t address = 0;
        mock->probes = 0;
        assert(kct_touch_controllers_probe(&bus, cases[index].controller, &address) ==
            (index == 4u ? ESP_ERR_NOT_SUPPORTED : ESP_OK));
        assert(mock->probes == (index == 0u ? 2u : index == 4u ? 0u : 1u));
        assert(address == (index == 4u ? 0 : cases[index].address));
        if(index == 0u)
        {
            assert(mock->addresses[0] == 0x5D && mock->addresses[1] == 0x14);
        }
    }
    mock->profile.touch_selection = KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_GT911;
    mock->profile.touch_i2c_address = 0x5D;
    assert(kct_touch_controllers_get_build_configuration(&configuration) == ESP_ERR_NOT_SUPPORTED);
    mock->profile.touch_controller_name = "GT911";
    assert(kct_touch_controllers_get_build_configuration(&configuration) == ESP_OK);
}

int main(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    test_profile_selection();
    kct_touch_controllers_device device = {0};
    device.controller = KCT_TOUCH_CONTROLLERS_CONTROLLER_GT911;
    device.device_handle = &mock->mock_device;
    device.screen_width_pixels = 480;
    device.screen_height_pixels = 272;
    device.initialized = true;
    kct_touch_controllers_point points[6] = {0};
    size_t count = 99;
    bool fresh = true;

    // No new report does not acknowledge or signal a release.
    prepare(0x01, 0, 10);
    assert(kct_touch_controllers_gt911_read_fresh_points(&device, points, 5, &count, &fresh, 10) == ESP_OK);
    assert(!fresh && count == 0 && mock->reads == 1 && mock->writes == 0);

    // A new empty report is a real release and is acknowledged once.
    prepare(0x80, 0, 10);
    assert(kct_touch_controllers_gt911_read_fresh_points(&device, points, 5, &count, &fresh, 10) == ESP_OK);
    assert(fresh && count == 0 && mock->reads == 1 && mock->writes == 1);

    // Decode, clamp and respect the caller's capacity without touching its guard element.
    points[1].contact_identifier = 99;
    prepare(0x82, 0, 10);
    assert(kct_touch_controllers_gt911_read_fresh_points(&device, points, 1, &count, &fresh, 10) == ESP_OK);
    assert(fresh && count == 1 && mock->reads == 2 && mock->writes == 1);
    assert(points[0].is_pressed && points[0].contact_identifier == 3 && points[0].x_position == 300 &&
        points[0].y_position == 271 && points[0].contact_area == 288);
    assert(points[1].contact_identifier == 99);

    // A report cannot be marked fresh after any failed transfer, including acknowledgement.
    for(unsigned failure = 1; failure <= 3; ++failure)
    {
        prepare(0x81, failure, 10);
        assert(
            kct_touch_controllers_gt911_read_fresh_points(&device, points, 5, &count, &fresh, 10) == ESP_ERR_TIMEOUT);
        assert(!fresh && count == 0 && mock->reads + mock->writes == failure);
    }

    // Reject invalid arguments and unrelated controllers without sending I2C transactions.
    prepare(0x81, 0, 10);
    assert(kct_touch_controllers_gt911_read_fresh_points(&device, points, 5, &count, &fresh, 0) == ESP_ERR_INVALID_ARG);
    assert(!fresh && count == 0 && mock->reads == 0 && mock->writes == 0);
    device.controller = KCT_TOUCH_CONTROLLERS_CONTROLLER_FT6336U;
    assert(
        kct_touch_controllers_gt911_read_fresh_points(&device, points, 5, &count, &fresh, 10) == ESP_ERR_NOT_SUPPORTED);
    assert(!fresh && count == 0 && mock->reads == 0 && mock->writes == 0);
    device.controller = KCT_TOUCH_CONTROLLERS_CONTROLLER_GT911;

    // Keep the old read API and its original per-transfer timeout unchanged.
    prepare(0x80, 0, 100);
    assert(kct_touch_controllers_read_points(&device, points, 5, &count) == ESP_OK);
    assert(count == 0 && mock->reads == 1 && mock->writes == 1);
    prepare(0x8f, 0, 100);
    points[5].contact_identifier = 99;
    assert(kct_touch_controllers_read_points(&device, points, 6, &count) == ESP_OK);
    assert(count == 5 && mock->reads == 2 && mock->writes == 1 && points[5].contact_identifier == 99);
    puts("PASS GT911 fresh report, release, transfer counts, timeout, capacity and legacy API");

    return 0;
}

// End of file.
