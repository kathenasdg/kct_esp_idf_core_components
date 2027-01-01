///
/// @file kct_device_configuration_capabilities.h
///
/// @brief Shared controller capabilities for build-time profiles and firmware.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#pragma once

#include <stdbool.h>
#include <stdint.h>

/// @brief Identifies the touch-controller selection stored in a device profile.
/// @details A concrete controller chooses a driver, whereas AUTOMATIC permits probing of supported controllers and NONE
/// disables touch selection.
typedef enum
{
    /// @brief Probe the supported automatically detectable controllers.
    KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_AUTOMATIC = 0,
    /// @brief Use the GT911 touch controller.
    KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_GT911,
    /// @brief Use the generic touch-controller selection.
    KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_GENERIC,
    /// @brief No touch controller is selected.
    KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_NONE,
    /// @brief Indicate an unsupported or unrecognised selection.
    KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_UNSUPPORTED,
    /// @brief Use the FT6336U touch controller.
    KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_FT6336U,
    /// @brief Use the CST816S touch controller.
    KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_CST816S,
    /// @brief Use the CST9220 touch controller.
    KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_CST9220
} kct_device_configuration_touch_selection;

/// @brief Selects a built-in driver or an application-supplied I2C adapter.
typedef enum
{
    KCT_TOUCH_CONTROLLERS_CONTROLLER_GT911 = 0,
    KCT_TOUCH_CONTROLLERS_CONTROLLER_GENERIC,
    KCT_TOUCH_CONTROLLERS_CONTROLLER_FT6336U,
    KCT_TOUCH_CONTROLLERS_CONTROLLER_CST816S,
    KCT_TOUCH_CONTROLLERS_CONTROLLER_CST9220
} kct_touch_controllers_controller;

/// @brief Interface flags used by the three capability masks.
/// @details These are individual bit values, not sequential interface IDs.
enum
{
    KCT_DEVICE_CONFIGURATION_INTERFACE_SPI = 1u,
    KCT_DEVICE_CONFIGURATION_INTERFACE_QSPI = 2u,
    KCT_DEVICE_CONFIGURATION_INTERFACE_RGB = 4u
};

/// @brief Capabilities describe a controller driver, not a complete device board.
typedef struct
{
    /// @brief Case-sensitive controller name used for lookups.
    const char *controller_name;
    /// @brief Bit mask of bus modes the driver can handle.
    uint16_t driver_interfaces;
    /// @brief Bus pins supported by the YAML schema.
    uint16_t yaml_profile_interfaces;
    /// @brief No further panel-specific start-up data needed.
    uint16_t ready_profile_interfaces;
} kct_device_configuration_display_capability;

/// @brief Touch controller metadata used to validate the selected I2C connection.
typedef struct
{
    /// @brief Case-sensitive controller name used for lookups.
    const char *controller_name;
    kct_device_configuration_touch_selection selection;
    kct_touch_controllers_controller controller;
    bool automatic; ///< Eligible for automatic profile selection.
    uint8_t addresses[2]; ///< Probe order, with the preferred address first.
    uint8_t address_count; ///< Zero for a generic adapter with a caller-supplied address.
} kct_device_configuration_touch_capability;

/// @brief Find the registered capabilities of a display controller.
/// @details Look up controller by its exact, case-sensitive name in built-in capability table.
/// @param controller_name Display controller name from a profile.
/// @return A borrowed, immutable table entry, or NULL if not recognised.
const kct_device_configuration_display_capability *kct_device_configuration_find_display_capability(
    const char *controller_name);

/// @brief Convert a display interface name to a capability flag.
/// @details SPI, QSPI and RGB are represented by distinct bits for use in capability masks.
/// @param interface_name Case-sensitive interface label.
/// @return The matching interface bit, or zero for an unknown or absent name.
unsigned int kct_device_configuration_interface_bit(const char *interface_name);

/// @brief Check driver-level display interface support.
/// @details Driver support alone does not mean that the current YAML schema describes all the pins or that a panel can
/// be started without extra configuration.
/// @param controller_name Display controller name.
/// @param interface_name Requested bus name.
/// @return true if the registered driver supports the requested interface.
bool kct_device_configuration_display_supports_interface(const char *controller_name, const char *interface_name);

/// @brief Check whether a display bus can be described in YAML.
/// @details The profile schema intentionally supports fewer interface variants than some drivers; for example, RGB
/// timing and pin assignments are not currently represented.
/// @param controller_name Display controller name.
/// @param interface_name Requested bus name.
/// @return true if that controller and bus can be configured by the YAML schema.
bool kct_device_configuration_display_yaml_supports_interface(const char *controller_name, const char *interface_name);

/// @brief Check profile-based panel initialisation readiness.
/// @details This stricter capability flag identifies combinations that do not require additional panel-specific
/// initialisation data beyond the existing profile.
/// @param controller_name Display controller name.
/// @param interface_name Requested bus name.
/// @return true if the configuration is marked ready for profile-based start-up.
bool kct_device_configuration_display_profile_is_ready(const char *controller_name, const char *interface_name);

/// @brief Find built-in information about a touch controller.
/// @details The entry contains the expected selection and the permitted probe addresses.
/// @param controller_name Exact, case-sensitive controller name.
/// @return A borrowed immutable entry, or NULL if not recognised.
const kct_device_configuration_touch_capability *kct_device_configuration_find_touch_capability(
    const char *controller_name);

/// @brief Return the probe rules for a driver, or NULL for an unknown driver.
const kct_device_configuration_touch_capability *kct_device_configuration_touch_for_driver(
    kct_touch_controllers_controller controller);

/// @brief Match an explicit selection or an eligible automatic controller.
bool kct_device_configuration_touch_selection_matches(const kct_device_configuration_touch_capability *touch,
    kct_device_configuration_touch_selection selection);

/// @brief Check a seven-bit address against the probe list or a generic adapter.
bool kct_device_configuration_touch_address_is_valid(const kct_device_configuration_touch_capability *touch,
    int address);

// End of file.
