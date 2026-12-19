///
/// @file kct_touch_display_and_mcu_development_devices.c
///
/// @brief Coordinates microcontroller validation, touch registration, display setup, and teardown.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <string.h>

#include "kct_touch_display_and_mcu_development_devices.h"

/// @brief Validates all display, I2C, touch-selection, and required-feature settings.
/// @param configuration Configuration whose values are checked or copied.
/// @return ESP_OK on success or an ESP-IDF error code on failure.
static esp_err_t kct_touch_display_and_mcu_development_devices_validate_configuration(
    const kct_touch_display_and_mcu_development_devices_configuration *configuration)
{
    if(configuration == NULL
        || configuration->touch_i2c_bus_handle == NULL
        || configuration->touch_i2c_clock_frequency_hertz == 0u
        || (configuration->gt911_hardware_reset_enabled &&
            configuration->touch_selection !=
                KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_GT911)
        || (configuration->ft6336u_hardware_reset_enabled &&
            configuration->touch_selection !=
                KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_FT6336U)
        || (configuration->cst816s_hardware_reset_enabled &&
            configuration->touch_selection !=
                KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_CST816S)
        || (configuration->cst9220_hardware_reset_enabled &&
            configuration->touch_selection !=
                KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_CST9220)
        || configuration->touch_selection <
            KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_AUTOMATIC
        || (configuration->touch_selection !=
            KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_AUTOMATIC &&
            configuration->touch_selection !=
                KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_GT911 &&
            configuration->touch_selection !=
                KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_FT6336U &&
            configuration->touch_selection !=
                KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_CST816S &&
            configuration->touch_selection !=
                KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_CST9220 &&
            configuration->touch_selection !=
                KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_GENERIC)
        || (configuration->touch_selection ==
            KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_GENERIC &&
            (configuration->generic_i2c_address == 0u ||
             configuration->generic_i2c_address > 0x7Fu ||
             configuration->generic_driver.read_product_identifier == NULL ||
             configuration->generic_driver.read_points == NULL)))
    {
        return ESP_ERR_INVALID_ARG;
    }

    // Display compatibility and wiring must be validated by the display
    // component, not by a second list in this combined controller.
    return kct_display_with_mcu_devices_validate_configuration(
        &configuration->display_configuration);
}

/// @brief Detects or verifies the selected touch controller on the caller-owned I2C bus.
/// @param touch_i2c_bus_handle Caller-owned I2C bus handle used by the composite component.
/// @param touch_selection Requested automatic or explicit touch-controller selection.
/// @param detected_touch_controller Output receiving the detected touch-controller model.
/// @param detected_touch_i2c_address Output receiving the detected seven-bit I2C address.
/// @return ESP_OK on success or an ESP-IDF error code on failure.
static esp_err_t kct_touch_display_and_mcu_development_devices_detect_touch(
    i2c_master_bus_handle_t touch_i2c_bus_handle,
    kct_device_configuration_touch_selection touch_selection,
    uint8_t generic_i2c_address, kct_touch_controllers_controller *detected_touch_controller,
    uint8_t *detected_touch_i2c_address)
{
    if(touch_i2c_bus_handle == NULL || detected_touch_controller == NULL
        || detected_touch_i2c_address == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t result;
    if(touch_selection == KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_GENERIC)
    {
        result = i2c_master_probe(touch_i2c_bus_handle, generic_i2c_address, 100);
        if(result == ESP_OK)
        {
            *detected_touch_controller = KCT_TOUCH_CONTROLLERS_CONTROLLER_GENERIC;
            *detected_touch_i2c_address = generic_i2c_address;
        }

        return result;
    }

    if(touch_selection == KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_FT6336U)
    {
        result = kct_touch_controllers_probe(touch_i2c_bus_handle,
            KCT_TOUCH_CONTROLLERS_CONTROLLER_FT6336U, detected_touch_i2c_address);
        if(result == ESP_OK)
        {
            *detected_touch_controller = KCT_TOUCH_CONTROLLERS_CONTROLLER_FT6336U;
        }

        return result;
    }

    if(touch_selection == KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_CST816S ||
       touch_selection == KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_CST9220)
    {
        const kct_touch_controllers_controller controller =
            touch_selection == KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_CST816S ?
            KCT_TOUCH_CONTROLLERS_CONTROLLER_CST816S : KCT_TOUCH_CONTROLLERS_CONTROLLER_CST9220;
        result = kct_touch_controllers_probe(touch_i2c_bus_handle,
            controller, detected_touch_i2c_address);
        if(result == ESP_OK)
        {
            *detected_touch_controller = controller;
        }

        return result;
    }

    if(touch_selection != KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_AUTOMATIC &&
        touch_selection != KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_GT911)
    {
        return ESP_ERR_INVALID_ARG;
    }

    result = kct_touch_controllers_probe(touch_i2c_bus_handle,
        KCT_TOUCH_CONTROLLERS_CONTROLLER_GT911, detected_touch_i2c_address);
    if(result == ESP_OK)
    {
        *detected_touch_controller = KCT_TOUCH_CONTROLLERS_CONTROLLER_GT911;

        return ESP_OK;
    }

    // Do not mask a stuck I2C bus timeout as a missing FT6336U device.
    if(touch_selection == KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_AUTOMATIC &&
        result == ESP_ERR_NOT_FOUND)
    {
        result = kct_touch_controllers_probe(touch_i2c_bus_handle,
            KCT_TOUCH_CONTROLLERS_CONTROLLER_FT6336U, detected_touch_i2c_address);
        if(result == ESP_OK)
        {
            *detected_touch_controller = KCT_TOUCH_CONTROLLERS_CONTROLLER_FT6336U;
        }
    }

    return result;
}

/// @brief Validates the microcontroller, registers touch I2C, and initialises touch and display.
/// @param controller Caller-owned composite display/touch object.
/// @param configuration Configuration whose values are checked or copied.
/// @return ESP_OK on success or an ESP-IDF error code on failure.
esp_err_t kct_touch_display_and_mcu_development_devices_initialize(
    kct_touch_display_and_mcu_development_devices *controller,
    const kct_touch_display_and_mcu_development_devices_configuration *configuration)
{
    if(controller == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    // A failed earlier cleanup may have left a profile-owned I2C bus.
    // Never erase that handle with the memset below: allow cleanup to retry.
    if(controller->initialized ||
        controller->touch_i2c_device_registered ||
        controller->display_initialization_attempted ||
        controller->owned_touch_i2c_bus_handle != NULL)
    {
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t result =
        kct_touch_display_and_mcu_development_devices_validate_configuration(configuration);
    if(result != ESP_OK)
    {
        return result;
    }

    memset(controller, 0, sizeof(*controller));

    // Detect into a temporary complete record. The composite needs only the primary processor for
    // ongoing operation, so no companion memory is retained.
    kct_esp_microcontrollers_snapshot detected_microcontrollers;
    result = kct_esp_microcontrollers_detect(&detected_microcontrollers);
    if(result != ESP_OK)
    {
        return result;
    }

    controller->primary_microcontroller =
        detected_microcontrollers.primary_microcontroller;

    result = kct_esp_microcontrollers_validate_required_features(
        &controller->primary_microcontroller,
        configuration->required_microcontroller_feature_flags);
    if(result != ESP_OK)
    {
        return result;
    }

    if(configuration->gt911_hardware_reset_enabled)
    {
        result = kct_touch_controllers_gt911_prepare(
            configuration->gt911_reset_gpio_number,
            configuration->gt911_interrupt_gpio_number,
            configuration->gt911_i2c_address);
        if(result != ESP_OK)
        {
            return result;
        }
    }

    // The GT911 startup sequence leaves INT configured as an input.
    // A graphics application may then check its level without an I2C read.
    controller->gt911_touch_interrupt_ready =
        configuration->gt911_hardware_reset_enabled;
    controller->gt911_interrupt_gpio_number =
        configuration->gt911_interrupt_gpio_number;

    if(configuration->ft6336u_hardware_reset_enabled)
    {
        result = kct_touch_controllers_ft6336u_prepare(
            configuration->ft6336u_reset_gpio_number);
        if(result != ESP_OK)
        {
            return result;
        }
    }

    if(configuration->cst816s_hardware_reset_enabled)
    {
        result = kct_touch_controllers_cst816s_prepare(
            configuration->cst816s_reset_gpio_number);
        if(result != ESP_OK)
        {
            return result;
        }
    }

    if(configuration->cst9220_hardware_reset_enabled)
    {
        result = kct_touch_controllers_cst9220_prepare(
            configuration->cst9220_reset_gpio_number);
        if(result != ESP_OK)
        {
            return result;
        }
    }

    result = kct_touch_display_and_mcu_development_devices_detect_touch(
        configuration->touch_i2c_bus_handle,
        configuration->touch_selection,
        configuration->generic_i2c_address,
        &controller->detected_touch_controller,
        &controller->detected_touch_i2c_address);
    if(result != ESP_OK)
    {
        return result;
    }

    result = kct_touch_controllers_add_i2c_device(
        configuration->touch_i2c_bus_handle,
        controller->detected_touch_i2c_address,
        configuration->touch_i2c_clock_frequency_hertz,
        &controller->touch_i2c_device_handle);
    if(result != ESP_OK)
    {
        return result;
    }
    controller->touch_i2c_device_registered = true;

    if(controller->detected_touch_controller ==
        KCT_TOUCH_CONTROLLERS_CONTROLLER_GENERIC)
    {
        result = kct_touch_controllers_initialize_generic(
            &controller->touch_device,
            controller->touch_i2c_device_handle,
            configuration->display_configuration.panel_width_pixels,
            configuration->display_configuration.panel_height_pixels,
            &configuration->generic_driver);
    }
    else
    {
        result = kct_touch_controllers_initialize(
            &controller->touch_device,
            controller->detected_touch_controller,
            controller->touch_i2c_device_handle,
            configuration->display_configuration.panel_width_pixels,
            configuration->display_configuration.panel_height_pixels);
    }

    if(result == ESP_OK)
    {
        controller->display_initialization_attempted = true;
        result = kct_display_with_mcu_devices_initialize(
            &controller->display_device,
            &configuration->display_configuration);
    }

    if(result != ESP_OK)
    {
        kct_touch_display_and_mcu_development_devices_deinitialize(controller);
    
        return result;
    }
    controller->initialized = true;

    return ESP_OK;
}

/// @brief Initialise the selected YAML profile without requiring application-side bus setup.
static esp_err_t kct_touch_display_and_mcu_development_devices_profile_initialize_on_bus(
    kct_touch_display_and_mcu_development_devices *controller,
    i2c_master_bus_handle_t borrowed_bus_handle)
{
    if(controller == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    if(controller->initialized ||
        controller->touch_i2c_device_registered ||
        controller->display_initialization_attempted ||
        controller->owned_touch_i2c_bus_handle != NULL)
    {
        return ESP_ERR_INVALID_STATE;
    }

    const kct_device_configuration_profile *profile =
        kct_device_configuration_get_display_with_mcu_devices_build_profile();

    if(profile == NULL || !profile->touch_runtime_supported ||
        profile->touch_i2c_data_gpio_number < 0 ||
        profile->touch_i2c_clock_gpio_number < 0 ||
        profile->touch_i2c_clock_frequency_hertz == 0u ||
        (profile->touch_selection == KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_GT911 &&
            profile->touch_i2c_address < 0) ||
        profile->touch_selection == KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_NONE ||
        profile->touch_selection == KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_UNSUPPORTED ||
        profile->touch_selection == KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_GENERIC)
    {
        // Generic touch callbacks are application code and cannot be supplied
        // by YAML.
        return ESP_ERR_NOT_SUPPORTED;
    }

    kct_touch_display_and_mcu_development_devices_configuration configuration = {0};

    esp_err_t result = kct_display_with_mcu_devices_get_build_configuration(
        &configuration.display_configuration);
    if(result != ESP_OK)
    {
        return result;
    }

    i2c_master_bus_handle_t bus_handle = borrowed_bus_handle;

    if(bus_handle == NULL)
    {
        i2c_master_bus_config_t bus_configuration = {0};
        bus_configuration.i2c_port = profile->touch_i2c_port == 1u ? I2C_NUM_1 : I2C_NUM_0;
        bus_configuration.sda_io_num = profile->touch_i2c_data_gpio_number;
        bus_configuration.scl_io_num = profile->touch_i2c_clock_gpio_number;
        bus_configuration.clk_source = I2C_CLK_SRC_DEFAULT;
        bus_configuration.glitch_ignore_cnt = 7u;
        bus_configuration.flags.enable_internal_pullup = true;

        result = i2c_new_master_bus(&bus_configuration, &bus_handle);
        if(result != ESP_OK)
        {
            return result;
        }
    }

    configuration.touch_i2c_bus_handle = bus_handle;
    configuration.touch_selection = profile->touch_selection;
    configuration.touch_i2c_clock_frequency_hertz = profile->touch_i2c_clock_frequency_hertz;
    configuration.gt911_reset_gpio_number = profile->touch_reset_gpio_number;
    configuration.gt911_interrupt_gpio_number = profile->touch_interrupt_gpio_number;
    configuration.gt911_i2c_address = profile->touch_i2c_address;
    configuration.gt911_hardware_reset_enabled = profile->touch_selection ==
         KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_GT911;

    configuration.ft6336u_reset_gpio_number = profile->touch_reset_gpio_number;
    configuration.ft6336u_hardware_reset_enabled = profile->touch_selection ==
        KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_FT6336U && profile->touch_reset_gpio_number >= 0;

    configuration.cst816s_reset_gpio_number = profile->touch_reset_gpio_number;
    configuration.cst816s_hardware_reset_enabled = profile->touch_selection ==
         KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_CST816S && profile->touch_reset_gpio_number >= 0;

    configuration.cst9220_reset_gpio_number = profile->touch_reset_gpio_number;
    configuration.cst9220_hardware_reset_enabled = profile->touch_selection ==
        KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_CST9220 && profile->touch_reset_gpio_number >= 0;

    // The explicit initialiser clears the device object. Store bus ownership only after calling
    // it, including on failure, so the same teardown path is used.
    result = kct_touch_display_and_mcu_development_devices_initialize(
        controller, &configuration);

    controller->owned_touch_i2c_bus_handle =
        borrowed_bus_handle == NULL ? bus_handle : NULL;

    if(result == ESP_OK)
    {
        result = kct_touch_display_and_mcu_development_devices_fill_rectangle(
            controller, 0u, 0u,
            controller->display_device.active_width_pixels - 1u,
            controller->display_device.active_height_pixels - 1u,
            0x0000u);
    }

    if(result == ESP_OK &&
        configuration.display_configuration.backlight_gpio_configured)
    {
        result = kct_touch_display_and_mcu_development_devices_set_backlight(
            controller, true);
    }

    if(result != ESP_OK)
    {
        esp_err_t cleanup_result = kct_touch_display_and_mcu_development_devices_deinitialize(
            controller);

        // Never report successful cleanup if the I2C bus could not be released.
        return cleanup_result == ESP_OK ? result : cleanup_result;
    }

    return ESP_OK;
}

/// @brief Initialise from YAML, owning the I2C bus selected by the profile.
esp_err_t kct_touch_display_and_mcu_development_devices_initialize_from_build_profile(
    kct_touch_display_and_mcu_development_devices *controller)
{
    return kct_touch_display_and_mcu_development_devices_profile_initialize_on_bus(
        controller, NULL);
}

/// @brief Initialise from YAML while borrowing a caller-owned I2C bus.
esp_err_t kct_touch_display_and_mcu_development_devices_initialize_from_build_profile_with_bus(
    kct_touch_display_and_mcu_development_devices *controller,
    i2c_master_bus_handle_t bus_handle)
{
    if(bus_handle == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    return kct_touch_display_and_mcu_development_devices_profile_initialize_on_bus(
        controller, bus_handle);
}

/// @brief Returns touch points through the owned touch-device instance.
/// @param controller Caller-owned composite display/touch object.
/// @param touch_points Caller-owned output array for decoded touch points.
/// @param touch_point_capacity Number of touch-point elements available in the output array.
/// @param touch_point_count Output receiving the number of decoded touch points.
/// @return ESP_OK on success or an ESP-IDF error code on failure.
esp_err_t kct_touch_display_and_mcu_development_devices_read_touch_points(
    kct_touch_display_and_mcu_development_devices *controller,
    kct_touch_controllers_point *touch_points, size_t touch_point_capacity,
    size_t *touch_point_count)
{
    if(controller == NULL ||
        !controller->initialized)
    {
        return ESP_ERR_INVALID_STATE;
    }

    return kct_touch_controllers_read_points(
        &controller->touch_device,
        touch_points,
        touch_point_capacity,
        touch_point_count);
}

/// @brief Writes one pixel through the integrated display instance.
/// @param controller Caller-owned composite display/touch object.
/// @param x_position Horizontal pixel coordinate in the display current logical orientation.
/// @param y_position Vertical pixel coordinate in the display current logical orientation.
/// @param rgb565_colour Colour value encoded as 5-bit red, 6-bit green, and 5-bit blue.
/// @return ESP_OK on success or an ESP-IDF error code on failure.
esp_err_t kct_touch_display_and_mcu_development_devices_write_pixel(
    kct_touch_display_and_mcu_development_devices *controller,
    uint16_t x_position, uint16_t y_position, uint16_t rgb565_colour)
{
    if(controller == NULL ||
        !controller->initialized)
    {
        return ESP_ERR_INVALID_STATE;
    }

    return kct_display_with_mcu_devices_write_pixel(
        &controller->display_device,
        x_position, y_position, rgb565_colour);
}

/// @brief Fills one display rectangle through the integrated display instance.
/// @param controller Caller-owned composite display/touch object.
/// @param x_start Inclusive first horizontal pixel coordinate.
/// @param y_start Inclusive first vertical pixel coordinate.
/// @param x_end Inclusive final horizontal pixel coordinate.
/// @param y_end Inclusive final vertical pixel coordinate.
/// @param rgb565_colour Colour value encoded as 5-bit red, 6-bit green, and 5-bit blue.
/// @return ESP_OK on success or an ESP-IDF error code on failure.
esp_err_t kct_touch_display_and_mcu_development_devices_fill_rectangle(
    kct_touch_display_and_mcu_development_devices *controller,
    uint16_t x_start, uint16_t y_start, uint16_t x_end, uint16_t y_end, uint16_t rgb565_colour)
{
    if(controller == NULL ||
        !controller->initialized)
    {
        return ESP_ERR_INVALID_STATE;
    }

    return kct_display_with_mcu_devices_fill_rectangle(
        &controller->display_device, x_start,
        y_start, x_end, y_end, rgb565_colour);
}

/// @brief Controls the backlight on the display owned by the integrated component.
/// @param controller Caller-owned initialised touch/display object.
/// @param enabled True to enable the backlight; false to disable it.
/// @return ESP_OK on success or an ESP-IDF error code.
esp_err_t kct_touch_display_and_mcu_development_devices_set_backlight(
    kct_touch_display_and_mcu_development_devices *controller, bool enabled)
{
    if(controller == NULL ||
        !controller->initialized)
    {
        return ESP_ERR_INVALID_STATE;
    }

    return kct_display_with_mcu_devices_set_backlight(
        &controller->display_device, enabled);
}

/// @brief Controls colour inversion on the display owned by the integrated component.
/// @param controller Caller-owned initialised composite object.
/// @param invert_colour_data True to enable colour inversion; false to disable it.
/// @return ESP_OK on success or an ESP-IDF error code.
esp_err_t kct_touch_display_and_mcu_development_devices_invert_colour(
    kct_touch_display_and_mcu_development_devices *controller,
    bool invert_colour_data)
{
    if(controller == NULL ||
        !controller->initialized)
    {
        return ESP_ERR_INVALID_STATE;
    }

    return kct_display_with_mcu_devices_invert_colour(
        &controller->display_device, invert_colour_data);
}

/// @brief Updates display orientation only; touch readings retain raw sensor axes.
/// @param controller Caller-owned composite display/touch object.
/// @param rotation Logical rotation requested by the caller.
/// @return ESP_OK on success or an ESP-IDF error code on failure.
esp_err_t kct_touch_display_and_mcu_development_devices_set_rotation(
    kct_touch_display_and_mcu_development_devices *controller,
    kct_display_with_mcu_devices_rotation rotation)
{

    if(controller == NULL ||
        !controller->initialized)
    {
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t result = kct_display_with_mcu_devices_set_rotation(
        &controller->display_device, rotation);
    if(result != ESP_OK)
    {
        return result;
    }

    return ESP_OK;
}

/// @brief Removes the registered touch device and releases the display GPIO resources.
/// @param controller Caller-owned composite display/touch object.
/// @return ESP_OK on success or an ESP-IDF error code on failure.
esp_err_t kct_touch_display_and_mcu_development_devices_deinitialize(
    kct_touch_display_and_mcu_development_devices *controller)
{
    esp_err_t first_error = ESP_OK;
    esp_err_t result;

    if(controller == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    if(controller->display_device.rgb_framebuffer_leased)
    {
        return ESP_ERR_INVALID_STATE;
    }

    if(controller->touch_i2c_device_registered)
    {
        result = kct_touch_controllers_remove_i2c_device(
            &controller->touch_i2c_device_handle);

        if(result != ESP_OK)
        {
            first_error = result;
        }
        else
        {
            kct_touch_controllers_deinitialize(&controller->touch_device);
            controller->touch_i2c_device_registered = false;
        }
    }

    if(controller->display_initialization_attempted)
    {
        result = kct_display_with_mcu_devices_deinitialize(
            &controller->display_device);

        if(result != ESP_OK && first_error == ESP_OK)
        {
            first_error = result;
        }

        if(result == ESP_OK)
        {
            controller->display_initialization_attempted = false;
        }
    }

    controller->initialized = false;

    // The manual API never takes ownership of its caller-supplied I2C bus.
    // Profile initialisation creates a separate bus and must release it only
    // after the registered touch device has been removed successfully.
    if(controller->owned_touch_i2c_bus_handle != NULL &&
        !controller->touch_i2c_device_registered &&
        !controller->display_initialization_attempted)
        {
        result = i2c_del_master_bus(
            controller->owned_touch_i2c_bus_handle);

        if(result == ESP_OK)
        {
            controller->owned_touch_i2c_bus_handle = NULL;
        }
        else if(first_error == ESP_OK)
        {
            first_error = result;
        }
    }

    return first_error;
}

/// @brief Forward geometry queries to the owned display rather than duplicate state.
esp_err_t kct_touch_display_and_mcu_development_devices_get_dimensions(
    const kct_touch_display_and_mcu_development_devices *controller,
    uint16_t *width_pixels, uint16_t *height_pixels)
{
    if(controller == NULL ||
        !controller->initialized)
    {
        return ESP_ERR_INVALID_ARG;
    }

    return kct_display_with_mcu_devices_get_dimensions(
        &controller->display_device, width_pixels, height_pixels);
}

/// @brief Forward an RGB565 bitmap to the integrated display controller.
esp_err_t kct_touch_display_and_mcu_development_devices_draw_rgb565(
    kct_touch_display_and_mcu_development_devices *controller, uint16_t x_start,
    uint16_t y_start, uint16_t x_end, uint16_t y_end,
    const uint16_t *pixels, size_t pixel_capacity)
{
    if(controller == NULL || !controller->initialized)
    {
        return ESP_ERR_INVALID_STATE;
    }

    return kct_display_with_mcu_devices_draw_rgb565(&controller->display_device,
        x_start, y_start, x_end, y_end, pixels, pixel_capacity);
}

// End of file.
