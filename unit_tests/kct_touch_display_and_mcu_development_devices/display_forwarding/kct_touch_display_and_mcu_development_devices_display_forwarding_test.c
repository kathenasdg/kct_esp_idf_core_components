///
/// @file kct_touch_display_and_mcu_development_devices_display_forwarding_test.c
///
/// @brief Verify display delegation and touch-display lifetime management.
///
/// Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <string.h>

#include "kct_unit_test_check.h"
#include "kct_touch_display_and_mcu_development_devices.h"

// Only these interactions are expected in the lifecycle scenario.

/// @brief Test double for kct_display_with_mcu_devices_validate_configuration().
esp_err_t kct_display_with_mcu_devices_validate_configuration(
    const kct_display_with_mcu_devices_configuration *configuration)
{
    kct_unit_test_check(configuration != NULL, __FILE__, __LINE__);
    return ESP_OK;
}

/// @brief Test double for kct_esp_microcontrollers_detect().
esp_err_t kct_esp_microcontrollers_detect(kct_esp_microcontrollers_snapshot *snapshot)
{
    memset(snapshot, 0, sizeof(*snapshot));
    return ESP_OK;
}

/// @brief Test double for kct_esp_microcontrollers_validate_required_features().
esp_err_t kct_esp_microcontrollers_validate_required_features(const kct_esp_microcontrollers_device_snapshot *snapshot,
    uint32_t flags)
{
    kct_unit_test_check(snapshot != NULL, __FILE__, __LINE__);
    kct_unit_test_check(0u == flags, __FILE__, __LINE__);
    return ESP_OK;
}

typedef struct
{
    unsigned forwarded_call_count;
    unsigned removed_device_count;
    unsigned display_stop_count;
    struct kct_mock_i2c_bus bus_token;
    struct kct_mock_i2c_device device_token;
    bool display_failure;
    bool touch_failure;
    unsigned display_start_count;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture;
    return &fixture;
}

/// @brief Test double for kct_touch_controllers_probe().
esp_err_t kct_touch_controllers_probe(i2c_master_bus_handle_t bus, kct_touch_controllers_controller controller,
    uint8_t *address)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(bus == &mock->bus_token, __FILE__, __LINE__);
    kct_unit_test_check(KCT_TOUCH_CONTROLLERS_CONTROLLER_FT6336U == controller, __FILE__, __LINE__);
    *address = 0x38;
    return ESP_OK;
}

/// @brief Test double for kct_touch_controllers_add_i2c_device().
esp_err_t kct_touch_controllers_add_i2c_device(i2c_master_bus_handle_t bus, uint8_t address, uint32_t frequency_hertz,
    i2c_master_dev_handle_t *device)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(bus == &mock->bus_token, __FILE__, __LINE__);
    kct_unit_test_check(0x38 == address, __FILE__, __LINE__);
    kct_unit_test_check(100000u == frequency_hertz, __FILE__, __LINE__);
    *device = &mock->device_token;
    return ESP_OK;
}

/// @brief Test double for kct_touch_controllers_initialize().
esp_err_t kct_touch_controllers_initialize(kct_touch_controllers_device *device,
    kct_touch_controllers_controller controller, i2c_master_dev_handle_t device_handle, uint16_t width, uint16_t height)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(device != NULL, __FILE__, __LINE__);
    kct_unit_test_check(KCT_TOUCH_CONTROLLERS_CONTROLLER_FT6336U == controller, __FILE__, __LINE__);
    kct_unit_test_check(device_handle == &mock->device_token, __FILE__, __LINE__);
    kct_unit_test_check(480 == width, __FILE__, __LINE__);
    kct_unit_test_check(272 == height, __FILE__, __LINE__);
    return mock->touch_failure ? ESP_FAIL : ESP_OK;
}

/// @brief Test double for kct_display_with_mcu_devices_initialize().
esp_err_t kct_display_with_mcu_devices_initialize(kct_display_with_mcu_devices *display,
    const kct_display_with_mcu_devices_configuration *configuration)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(display && configuration, __FILE__, __LINE__);
    ++mock->display_start_count;
    return mock->display_failure ? ESP_ERR_TIMEOUT : ESP_OK;
}

/// @brief Test double for kct_touch_controllers_remove_i2c_device().
esp_err_t kct_touch_controllers_remove_i2c_device(i2c_master_dev_handle_t *device)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(*device == &mock->device_token, __FILE__, __LINE__);
    *device = NULL;
    ++mock->removed_device_count;
    return ESP_OK;
}

/// @brief Test double for kct_touch_controllers_deinitialize().
esp_err_t kct_touch_controllers_deinitialize(kct_touch_controllers_device *device)
{
    kct_unit_test_check(device != NULL, __FILE__, __LINE__);
    return ESP_OK;
}

/// @brief Test double for kct_display_with_mcu_devices_deinitialize().
esp_err_t kct_display_with_mcu_devices_deinitialize(kct_display_with_mcu_devices *display)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(display != NULL, __FILE__, __LINE__);
    ++mock->display_stop_count;
    return ESP_OK;
}

// Unexercised dependency paths must fail loudly if entered.
/// @brief Fail immediately if an unexercised dependency is called.
static _Noreturn void unexpected_dependency_call(const char *function_name)
{
    fprintf(stderr, "Unexpected dependency call: %s\n", function_name);
    exit(EXIT_FAILURE);
}

/// @brief Test double for i2c_del_master_bus().
esp_err_t i2c_del_master_bus(i2c_master_bus_handle_t bus)
{
    (void)bus;
    unexpected_dependency_call(__func__);
}

/// @brief Test double for i2c_master_probe().
esp_err_t i2c_master_probe(i2c_master_bus_handle_t bus, uint16_t address, int timeout)
{
    (void)bus;
    (void)address;
    (void)timeout;
    unexpected_dependency_call(__func__);
}

/// @brief Test double for i2c_new_master_bus().
esp_err_t i2c_new_master_bus(const i2c_master_bus_config_t *configuration, i2c_master_bus_handle_t *bus)
{
    (void)configuration;
    (void)bus;
    unexpected_dependency_call(__func__);
}

/// @brief Test double for kct_device_configuration_get_display_with_mcu_devices_build_profile().
const kct_device_configuration_profile *kct_device_configuration_get_display_with_mcu_devices_build_profile(void)
{
    unexpected_dependency_call(__func__);
}

/// @brief Test double for kct_display_with_mcu_devices_get_build_configuration().
esp_err_t kct_display_with_mcu_devices_get_build_configuration(
    kct_display_with_mcu_devices_configuration *configuration)
{
    (void)configuration;
    unexpected_dependency_call(__func__);
}

/// @brief Test double for kct_display_with_mcu_devices_draw_rgb565().
esp_err_t kct_display_with_mcu_devices_draw_rgb565(kct_display_with_mcu_devices *display, uint16_t start_x,
    uint16_t start_y, uint16_t end_x, uint16_t end_y, const uint16_t *pixels, size_t pixel_count)
{
    (void)display;
    (void)start_x;
    (void)start_y;
    (void)end_x;
    (void)end_y;
    (void)pixels;
    (void)pixel_count;
    unexpected_dependency_call(__func__);
}

/// @brief Test double for kct_display_with_mcu_devices_invert_colour().
esp_err_t kct_display_with_mcu_devices_invert_colour(kct_display_with_mcu_devices *display, bool enabled)
{
    (void)display;
    (void)enabled;
    unexpected_dependency_call(__func__);
}

/// @brief Test double for kct_display_with_mcu_devices_set_backlight().
esp_err_t kct_display_with_mcu_devices_set_backlight(kct_display_with_mcu_devices *display, bool enabled)
{
    (void)display;
    (void)enabled;
    unexpected_dependency_call(__func__);
}

/// @brief Test double for kct_display_with_mcu_devices_set_rotation().
esp_err_t kct_display_with_mcu_devices_set_rotation(kct_display_with_mcu_devices *display,
    kct_display_with_mcu_devices_rotation rotation)
{
    (void)display;
    (void)rotation;
    unexpected_dependency_call(__func__);
}

/// @brief Test double for kct_display_with_mcu_devices_write_pixel().
esp_err_t kct_display_with_mcu_devices_write_pixel(kct_display_with_mcu_devices *display, uint16_t start_x,
    uint16_t start_y, uint16_t color)
{
    (void)display;
    (void)start_x;
    (void)start_y;
    (void)color;
    unexpected_dependency_call(__func__);
}

/// @brief Test double for kct_touch_controllers_cst816s_prepare().
esp_err_t kct_touch_controllers_cst816s_prepare(gpio_num_t reset_gpio)
{
    (void)reset_gpio;
    unexpected_dependency_call(__func__);
}

/// @brief Test double for kct_touch_controllers_cst9220_prepare().
esp_err_t kct_touch_controllers_cst9220_prepare(gpio_num_t reset_gpio)
{
    (void)reset_gpio;
    unexpected_dependency_call(__func__);
}

/// @brief Test double for kct_touch_controllers_ft6336u_prepare().
esp_err_t kct_touch_controllers_ft6336u_prepare(gpio_num_t reset_gpio)
{
    (void)reset_gpio;
    unexpected_dependency_call(__func__);
}

/// @brief Test double for kct_touch_controllers_gt911_prepare().
esp_err_t kct_touch_controllers_gt911_prepare(gpio_num_t reset_gpio, gpio_num_t interrupt_gpio, uint8_t address)
{
    (void)reset_gpio;
    (void)interrupt_gpio;
    (void)address;
    unexpected_dependency_call(__func__);
}

/// @brief Test double for kct_touch_controllers_initialize_generic().
esp_err_t kct_touch_controllers_initialize_generic(kct_touch_controllers_device *device,
    i2c_master_dev_handle_t device_handle, uint16_t width, uint16_t height,
    const kct_touch_controllers_generic_driver *generic_driver)
{
    (void)device;
    (void)device_handle;
    (void)width;
    (void)height;
    (void)generic_driver;
    unexpected_dependency_call(__func__);
}

/// @brief Test double for kct_touch_controllers_read_points().
esp_err_t kct_touch_controllers_read_points(kct_touch_controllers_device *device, kct_touch_controllers_point *points,
    size_t capacity, size_t *point_count)
{
    (void)device;
    (void)points;
    (void)capacity;
    (void)point_count;
    unexpected_dependency_call(__func__);
}

/// @brief Test double for kct_display_with_mcu_devices_get_dimensions().
esp_err_t kct_display_with_mcu_devices_get_dimensions(const kct_display_with_mcu_devices *display, uint16_t *width,
    uint16_t *height)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(display != NULL, __FILE__, __LINE__);
    ++mock->forwarded_call_count;
    *width = 480;
    *height = 272;
    return ESP_OK;
}

/// @brief Test double for kct_display_with_mcu_devices_fill_rectangle().
esp_err_t kct_display_with_mcu_devices_fill_rectangle(kct_display_with_mcu_devices *display, uint16_t start_x,
    uint16_t start_y, uint16_t end_x, uint16_t end_y, uint16_t color)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(display != NULL, __FILE__, __LINE__);
    ++mock->forwarded_call_count;
    kct_unit_test_check(1 == start_x, __FILE__, __LINE__);
    kct_unit_test_check(2 == start_y, __FILE__, __LINE__);
    kct_unit_test_check(3 == end_x, __FILE__, __LINE__);
    kct_unit_test_check(4 == end_y, __FILE__, __LINE__);
    kct_unit_test_check(0xf800 == color, __FILE__, __LINE__);
    return ESP_ERR_TIMEOUT;
}

/// @brief Verify display delegation and touch-display lifetime management.
static void test_display_forwarding_and_lifecycle(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_touch_display_and_mcu_development_devices controller = {0};
    uint16_t width = 0;
    uint16_t height = 0;

    // Reject delegation before the combined controller is ready.
    kct_unit_test_check(ESP_ERR_INVALID_ARG ==
            kct_touch_display_and_mcu_development_devices_get_dimensions(&controller, &width, &height),
        __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_INVALID_STATE ==
            kct_touch_display_and_mcu_development_devices_fill_rectangle(&controller, 1, 2, 3, 4, 0xf800),
        __FILE__, __LINE__);
    kct_unit_test_check(0u == mock->forwarded_call_count, __FILE__, __LINE__);

    // Forward display operations and preserve the underlying failure result.
    controller.initialized = true;
    kct_unit_test_check(ESP_OK ==
            kct_touch_display_and_mcu_development_devices_get_dimensions(&controller, &width, &height),
        __FILE__, __LINE__);
    kct_unit_test_check(480 == width, __FILE__, __LINE__);
    kct_unit_test_check(272 == height, __FILE__, __LINE__);
    kct_unit_test_check(ESP_ERR_TIMEOUT ==
            kct_touch_display_and_mcu_development_devices_fill_rectangle(&controller, 1, 2, 3, 4, 0xf800),
        __FILE__, __LINE__);
    kct_unit_test_check(2u == mock->forwarded_call_count, __FILE__, __LINE__);

    // Configure the borrowed I2C bus and touch controller.
    controller.initialized = false;
    kct_touch_display_and_mcu_development_devices_configuration configuration = {0};
    kct_unit_test_check(ESP_ERR_INVALID_ARG ==
            kct_touch_display_and_mcu_development_devices_initialize(&controller, &configuration),
        __FILE__, __LINE__);
    configuration.touch_i2c_bus_handle = &mock->bus_token;
    configuration.touch_i2c_clock_frequency_hertz = 100000;
    configuration.touch_selection = KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_FT6336U;
    configuration.display_configuration.panel_width_pixels = 480;
    configuration.display_configuration.panel_height_pixels = 272;

    // A failed touch startup removes the device without starting or stopping the display.
    mock->touch_failure = true;
    kct_unit_test_check(ESP_FAIL ==
            kct_touch_display_and_mcu_development_devices_initialize(&controller, &configuration),
        __FILE__, __LINE__);
    kct_unit_test_check(!controller.initialized && !controller.touch_i2c_device_registered &&
            !controller.display_initialization_attempted,
        __FILE__, __LINE__);
    kct_unit_test_check(
        mock->removed_device_count == 1u && mock->display_start_count == 0u && mock->display_stop_count == 0u, __FILE__,
        __LINE__);
    mock->removed_device_count = 0u;
    mock->touch_failure = false;

    // Release the registered touch device if display initialisation fails.
    mock->display_failure = true;
    kct_unit_test_check(ESP_ERR_TIMEOUT ==
            kct_touch_display_and_mcu_development_devices_initialize(&controller, &configuration),
        __FILE__, __LINE__);
    kct_unit_test_check(!controller.initialized && !controller.touch_i2c_device_registered &&
            !controller.display_initialization_attempted,
        __FILE__, __LINE__);
    kct_unit_test_check(1u == mock->removed_device_count, __FILE__, __LINE__);
    kct_unit_test_check(1u == mock->display_stop_count, __FILE__, __LINE__);

    // Retry initialisation, then release the owned resources.
    mock->display_failure = false;
    kct_unit_test_check(ESP_OK == kct_touch_display_and_mcu_development_devices_initialize(&controller, &configuration),
        __FILE__, __LINE__);
    kct_unit_test_check(controller.initialized && controller.touch_i2c_device_registered, __FILE__, __LINE__);
    kct_unit_test_check(ESP_OK == kct_touch_display_and_mcu_development_devices_deinitialize(&controller), __FILE__,
        __LINE__);
    kct_unit_test_check(2u == mock->removed_device_count, __FILE__, __LINE__);
    kct_unit_test_check(2u == mock->display_stop_count, __FILE__, __LINE__);
    kct_unit_test_check(!controller.initialized && !controller.touch_i2c_device_registered, __FILE__, __LINE__);
}

/// @brief Run the native component test scenarios.
int main(void)
{
    test_display_forwarding_and_lifecycle();
    return 0;
}

// End of file.
