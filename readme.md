# Kathenas Internal Read Me

Repository: KCT Framework Core Components.

Default branch: production

A framework of reusable components built on Espressif's ESP-IDF framework and other libraries,
supporting the development of embedded libraries and applications.

## Components

| Component | Purpose |
| --- | --- |
| `kct_audio_devices` | Audio devices, codecs and audio data transfer. |
| `kct_device_configuration` | YAML hardware profiles, capabilities and configuration validation. |
| `kct_device_session` | Application-level touch/display lifecycle with optional SD-card storage. |
| `kct_display_with_mcu_devices` | Display panels, controller chips and display transport protocols. |
| `kct_esp_microcontrollers` | Espressif microcontroller identity, features and diagnostics. |
| `kct_framework_version` | Typed framework version and version-string formatting. |
| `kct_io_expanders` | Control of GPIO expansion devices. |
| `kct_lvgl_system` | LVGL display/input integration, rendering and event processing. |
| `kct_mcu_development_devices` | MCU development-board profiles, hardware reporting and pin mapping. |
| `kct_motion_control` | Motion planning, kinematics and execution. |
| `kct_motor_and_cnc_shields` | Motor drivers, CNC shields, axis control and disabled-only shield commissioning. |
| `kct_storage_controllers` | SD-card and USB storage lifecycle and file access. |
| `kct_timers` | Timing, intervals and scheduling services. |
| `kct_touch_controllers` | Touch controller detection, configuration and contact reporting. |
| `kct_touch_display_and_mcu_development_devices` | Coordinated touch, display and microcontroller hardware integration. |

Primary interfaces are in each component's `include/` directory. The component-specific header
is the usual entry point; specialised object families may provide additional headers.

## Device profiles

Select the required YAML hardware profiles at CMake configure time:

- `KCT_DISPLAY_WITH_MCU_DEVICES_PROFILE`: the display device profile.
- `KCT_MCU_DEVELOPMENT_DEVICES_PROFILE`: the MCU development device profile.

The selections describe build-time wiring and capabilities, not runtime hardware detection.
Use matching named profiles for integrated touch/display development devices. A `generic` profile
does not identify a particular hardware model.

After changing selector names, recreate existing debug and balanced-release build directories or
remove their obsolete CMake cache entries before configuring again. The framework rejects old
selectors rather than silently choosing a generic profile.

## Development

See [KCT Framework coding conventions](coding_style.md) for component structure,
identifiers and API naming conventions.

Wireless readiness checks use the radio components already selected by the application.
Applications that start or inspect Wi-Fi/ESP-NOW or Bluetooth should list `esp_wifi` and/or
`bt` in their own ESP-IDF component requirements, enable the corresponding SDK features, and
leave `KCT_ENABLE_WIRELESS_CHECKS` enabled. The framework privately links those selected
drivers; it does not start the radios or force them into otherwise radio-free builds.

## Licence

GPL-3.0-or-later.

Developer: Philip Wyett, Kathenas.
