# Kathenas Internal Read Me

Repository: KCT Framework Core Components.

Default branch: production

A framework of reusable components built on Espressif's ESP-IDF framework and other libraries, supporting the
development of embedded libraries and applications.

## Device selection

Set `KCT_DEVICE_PROFILE` before including ESP-IDF project.cmake or supply it on the command line.
Use the filename without `.yaml` from [devices](kct_device_configuration/devices).

```sh
idf.py -D KCT_DEVICE_PROFILE=guition_jc4827w543c build
```

Missing, empty and unknown selections stop configuration. Select `generic` explicitly only for the
incomplete template. When upgrading, specify the intended device again to replace any cached default.

## Components

| Component | Purpose |
| --- | --- |
| `kct_audio_devices` | Synchronous I2S, codecs and [optional audio worker](kct_audio_devices/worker.md). |
| `kct_device_configuration` | YAML hardware profiles, capabilities and configuration validation. |
| `kct_device_session` | Application-level touch/display lifecycle with optional SD-card storage. |
| `kct_display_with_mcu_devices` | Display panels, controller chips and display transport protocols. |
| `kct_esp_microcontrollers` | Espressif microcontroller identity, features and diagnostics. |
| `kct_framework_version` | Typed framework version and version-string formatting. |
| `kct_io_expanders` | Control of GPIO expansion devices. |
| `kct_lvgl_system` | LVGL display/input integration, rendering and event processing. |
| `kct_mcu_development_devices` | MCU development-board profiles, hardware reporting and pin mapping. |
| `kct_motion_control` | Motion planning, kinematics and execution. |
| `kct_storage_controllers` | SD-card and USB storage lifecycle and file access. |
| `kct_timers` | Timing, intervals and scheduling services. |
| `kct_touch_controllers` | Touch controller detection, configuration and contact reporting. |
| `kct_touch_display_and_mcu_development_devices` | Coordinated touch, display and microcontroller hardware integration. |

Primary interfaces are in each component's `include/` directory. The component-specific header is the usual entry point;
specialised object families may provide additional headers.

Debug is the default build profile; balanced release is optional.

## Support

Be sure to read [Always and Nevers](always_and_nevers.md), it may save you a lot of grief.

Releases of the KCT Framework comes in a few forms.

- `production` branch - Should build and be useable, but has developer support only and only in as
  much the developer has time to do so. No support of a product be that Free and Open Source
  Software (FOSS) or commercial will be entered into when based on the branch.
- `tags` and `releases` - Will be supported as much as I am able. These releases will be supported
  for a period of one year unless marked as a Long Term Support (LTS) which will be supported for
  5 years from the date of release.
- Other support options will be entered into upon written agreement.

## Licence

GPL-3.0-or-later.

Developer: Philip Wyett, Kathenas.
