///
/// @file kct_device_configuration_capabilities.c
///
/// Central display and touch capability information, shared with YAML tools.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include <stddef.h>
#include <string.h>

#include "kct_device_configuration_capabilities.h"

/// Search the internal display capability table by name.
/// Only exact names published in the table can pass; the returned entry is never allocated or copied.
/// @param controller_name Case-sensitive controller label.
/// @return A capability entry or NULL.
const kct_device_configuration_display_capability *kct_device_configuration_find_display_capability(
    const char *controller_name)
{
    // YAML profile capability is narrower than driver capability. RGB panels require additional timing and GPIO
    // information absent from the current YAML schema.
    // Each entry lists three progressively narrower interface sets: what the driver implements, what the YAML
    // schema can describe and what can be initialised without additional panel-specific information.
    static const kct_device_configuration_display_capability capabilities[] =
    {
        {
            "NV3041A", KCT_DEVICE_CONFIGURATION_INTERFACE_SPI | KCT_DEVICE_CONFIGURATION_INTERFACE_QSPI,
            KCT_DEVICE_CONFIGURATION_INTERFACE_SPI | KCT_DEVICE_CONFIGURATION_INTERFACE_QSPI,
            KCT_DEVICE_CONFIGURATION_INTERFACE_QSPI
        },
        {"ILI6485", KCT_DEVICE_CONFIGURATION_INTERFACE_SPI, KCT_DEVICE_CONFIGURATION_INTERFACE_SPI, 0u},
        {"ST7701S", KCT_DEVICE_CONFIGURATION_INTERFACE_RGB, 0u, 0u},
        {
            "ST7796S", KCT_DEVICE_CONFIGURATION_INTERFACE_SPI, KCT_DEVICE_CONFIGURATION_INTERFACE_SPI,
            KCT_DEVICE_CONFIGURATION_INTERFACE_SPI
        },
        {"ST7262", KCT_DEVICE_CONFIGURATION_INTERFACE_RGB, 0u, 0u},
        {"CO5300", KCT_DEVICE_CONFIGURATION_INTERFACE_QSPI, KCT_DEVICE_CONFIGURATION_INTERFACE_QSPI, 0u}
    };

    if(controller_name == NULL)
    {
        return NULL;
    }

    for(size_t index = 0u; index < sizeof(capabilities) /
            sizeof(capabilities[0]);
        index++)
    {
        if(strcmp(controller_name, capabilities[index].controller_name) == 0)
        {
            return &capabilities[index];
        }
    }

    return NULL;
}

/// Map a textual bus interface onto its flag value.
/// Unknown names have no flag so callers can reject an unsupported configuration with a simple bit-mask test.
/// @param interface_name SPI, SPI4, QSPI or RGB.
/// @return The corresponding interface flag, or zero.
unsigned int kct_device_configuration_interface_bit(const char *interface_name)
{
    if(interface_name == NULL)
    {
        return 0u;
    }

    if(strcmp(interface_name, "SPI") == 0 || strcmp(interface_name, "SPI4") == 0)
    {
        return KCT_DEVICE_CONFIGURATION_INTERFACE_SPI;
    }

    if(strcmp(interface_name, "QSPI") == 0)
    {
        return KCT_DEVICE_CONFIGURATION_INTERFACE_QSPI;
    }

    if(strcmp(interface_name, "RGB") == 0)
    {
        return KCT_DEVICE_CONFIGURATION_INTERFACE_RGB;
    }

    return 0u;
}

/// Find the interface bit for a particular controller.
static unsigned int kct_device_configuration_controller_interface_bit(const char *controller_name,
    const char *interface_name)
{
    // Only ST7796S has the four-pin hardware SPI driver.
    if(interface_name != NULL && strcmp(interface_name, "SPI4") == 0 &&
        (controller_name == NULL || strcmp(controller_name, "ST7796S") != 0))
    {
        return 0u;
    }

    return kct_device_configuration_interface_bit(interface_name);
}

/// Check advertised driver support for the requested bus.
/// Driver support independent of narrower YAML schema and panel readiness capability sets.
/// @param controller_name Display controller.
/// @param interface_name Requested interface.
/// @return true if the driver capability mask includes the requested bus.
bool kct_device_configuration_display_supports_interface(const char *controller_name, const char *interface_name)
{
    const kct_device_configuration_display_capability *capability =
        kct_device_configuration_find_display_capability(controller_name);

    const unsigned int interface_bit =
        kct_device_configuration_controller_interface_bit(controller_name, interface_name);

    return capability != NULL && interface_bit != 0u && (capability->driver_interfaces & interface_bit) != 0u;
}

/// Check YAML schema coverage for a particular display bus.
/// Some controllers support more at the driver level than the current schema can describe.
/// @param controller_name Display controller.
/// @param interface_name Requested interface.
/// @return true if the schema capability mask includes the bus.
bool kct_device_configuration_display_yaml_supports_interface(const char *controller_name, const char *interface_name)
{
    const kct_device_configuration_display_capability *capability =
        kct_device_configuration_find_display_capability(controller_name);

    const unsigned int interface_bit =
        kct_device_configuration_controller_interface_bit(controller_name, interface_name);

    return capability != NULL && interface_bit != 0u && (capability->yaml_profile_interfaces & interface_bit) != 0u;
}

/// Check the minimum configuration needed for start-up.
/// Only controller and bus combinations flagged as needing no further panel-specific data are ready.
/// @param controller_name Display controller.
/// @param interface_name Requested interface.
/// @return true when the ready-profile capability mask includes the bus.
bool kct_device_configuration_display_profile_is_ready(const char *controller_name, const char *interface_name)
{
    const kct_device_configuration_display_capability *capability =
        kct_device_configuration_find_display_capability(controller_name);

    const unsigned int interface_bit =
        kct_device_configuration_controller_interface_bit(controller_name, interface_name);

    return capability != NULL && interface_bit != 0u && (capability->ready_profile_interfaces & interface_bit) != 0u;
}

/// @brief Keep profile selection, driver identity and I2C probe order together.
static const kct_device_configuration_touch_capability *kct_device_configuration_touch_table(size_t *count)
{
    static const kct_device_configuration_touch_capability entries[] =
    {
        {"GT911", KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_GT911,
            KCT_TOUCH_CONTROLLERS_CONTROLLER_GT911, true, {0x5D, 0x14}, 2},
        {"FT6336U", KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_FT6336U,
            KCT_TOUCH_CONTROLLERS_CONTROLLER_FT6336U, true, {0x38}, 1},
        {"CST816S", KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_CST816S,
            KCT_TOUCH_CONTROLLERS_CONTROLLER_CST816S, false, {0x15}, 1},
        {"CST9220", KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_CST9220,
            KCT_TOUCH_CONTROLLERS_CONTROLLER_CST9220, false, {0x5A}, 1},
        {"GENERIC", KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_GENERIC,
            KCT_TOUCH_CONTROLLERS_CONTROLLER_GENERIC, false, {0}, 0}
    };
    *count = sizeof(entries) / sizeof(entries[0]);
    return entries;
}

/// @brief Look up an exact controller name from a device profile.
const kct_device_configuration_touch_capability *kct_device_configuration_find_touch_capability(
    const char *controller_name)
{
    size_t count;
    const kct_device_configuration_touch_capability *entries = kct_device_configuration_touch_table(&count);
    for(size_t i = 0; controller_name != NULL && i < count; ++i)
    {
        if(strcmp(controller_name, entries[i].controller_name) == 0)
        {
            return &entries[i];
        }
    }
    return NULL;
}

/// @brief Locate the same metadata for a direct driver probe.
const kct_device_configuration_touch_capability *kct_device_configuration_touch_for_driver(
    kct_touch_controllers_controller controller)
{
    size_t count;
    const kct_device_configuration_touch_capability *entries = kct_device_configuration_touch_table(&count);
    for(size_t i = 0; i < count; ++i)
    {
        if(entries[i].controller == controller)
        {
            return &entries[i];
        }
    }
    return NULL;
}

/// @brief Explicit selection must match the controller even when automatic probing is available.
bool kct_device_configuration_touch_selection_matches(const kct_device_configuration_touch_capability *touch,
    kct_device_configuration_touch_selection selection)
{
    return touch != NULL && (selection == touch->selection ||
        (selection == KCT_DEVICE_CONFIGURATION_TOUCH_SELECTION_AUTOMATIC && touch->automatic));
}

/// @brief Generic adapters accept any seven-bit address. Other drivers require a listed address.
bool kct_device_configuration_touch_address_is_valid(const kct_device_configuration_touch_capability *touch,
    int address)
{
    if(touch == NULL || touch->address_count > sizeof(touch->addresses) || address < 0 || address > 127)
    {
        return false;
    }
    for(size_t i = 0; i < touch->address_count; ++i)
    {
        if(touch->addresses[i] == address)
        {
            return true;
        }
    }
    return touch->address_count == 0u;
}

// End of file.
