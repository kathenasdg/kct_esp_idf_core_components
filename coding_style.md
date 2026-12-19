# KCT Framework coding conventions

Apply these conventions to core components, shared helpers and new applications. Keep changes
focused: naming and formatting changes must not alter ownership, hardware selections, timing, binary
data or behaviour.

## Component and file structure

- Use `kct_<subsystem>` for the component directory and its primary header/source. Use
  `kct_<subsystem>_<role>` for specialised files; use `include/` for interfaces, `src/` for
  implementations and implementation-only headers, and `tools/` for host generators. Previously
  exposed internal headers remain in their existing locations.
- Where a component deliberately contains several object families (e.g. timers, motion and motor/CNC
  shields), use the particular object's established prefix: `kct_timer_`, `kct_motion_`,
  `kct_motor_driver_`, `kct_cnc_shield_` or `kct_cnc_motion_`.
- Name test suites for the owning component. Test sources follow `<component>_<feature>_test.c` and
  are registered in the native test CMake file.
- Include the file's actual basename in its Doxygen `@file` tag. Preserve its licence and
  attribution, use `#pragma once` for KCT headers, and finish C/header files with `// End of file.`
  followed by a newline.
- List the actual source filenames in CMake; build-profile settings are shared, not copied into
  individual components.

## Identifiers

| Kind | Convention | Example |
| --- | --- | --- |
| KCT object/type | Lowercase snake case, `kct_` prefix; no additional `_t` suffix | `kct_touch_display_and_mcu_development_devices` |
| KCT function | Object/family prefix, then a verb and descriptive object | `kct_audio_devices_write` |
| Private helper | `kct_` plus owning family, then operation | `kct_timer_shared_alarm` |
| Boolean predicate | Name the subject and condition | `kct_device_session_storage_is_ready` |
| Constants shared between modules | Uppercase snake case, `KCT_` prefix | `KCT_TIMER_MAX_WAIT_MICROSECONDS` |
| Local variable or member | Descriptive lowercase snake case | `configuration`, `pixel_index`, `first_error` |
| File-scope state or table | Use the owning family where appropriate | `kct_device_configuration_selected_profiles` |

Other rules:

- Use `initialize` / `deinitialize` for caller-owned objects; use `create` / `delete` where an API
  allocates and destroys an object.
- Use `initialize_from_build_profile` for startup from the selected YAML profile,
  `get_build_configuration` when returning the selected configuration, and `_with_bus` when
  explicitly borrowing a bus.
- Use `read` for live I/O, `get` for retrieving existing state, and `is_...` or `has_...` for
  boolean conditions. Use `result` for the current operation's `esp_err_t`; distinguish multiple
  results (e.g. `buffer_result`, `cleanup_result`, `first_error`) rather than shadowing them.
- Prefer `configuration` over `config`, `index` or a domain-specific iterator (e.g. `byte_index`),
  and `context` for an opaque callback argument. Declare loop variables within the loop when their
  value is not needed afterwards.
- Spell out units where ambiguous: `timeout_milliseconds`, `size_bytes`, `clock_frequency_hertz`,
  `position_millidegrees`. Keep externally defined identifiers (ESP-IDF, LVGL, standard C), schema
  keys and persisted names unchanged.
- Prefer British spelling for KCT-owned colour terminology. Preserve SDK spelling and existing
  persisted/YAML keys.
- Use the existing four-space indentation and Allman braces. Wrap long parameter lists or
  expressions at logical boundaries. Document public ownership, error handling, units and lifecycle
  requirements; do not duplicate comments mechanically.
