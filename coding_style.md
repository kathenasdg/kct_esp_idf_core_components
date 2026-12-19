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
  explicitly borrowing a bus. Use plain `initialize` when the caller provides a configuration.
  A dedicated profile object family (such as `kct_touch_controllers_profile_*`) already denotes
  the YAML-backed lifecycle; retain its `profile_initialize` and `profile_initialize_with_bus`
  names. An API using fixed built-in defaults may retain a paired `initialize` and
  `initialize_with_configuration` interface when neither loads a selected profile.
- Use the component prefix followed by `_PROFILE` for CMake selectors of YAML device profiles,
  e.g. `KCT_DISPLAY_WITH_MCU_DEVICES_PROFILE` and `KCT_MCU_DEVELOPMENT_DEVICES_PROFILE`.
  Reject obsolete selectors instead of silently changing hardware configuration.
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

## Common API vocabulary

Choose the verb that describes the operation and its actual contract. Do not imply a stronger
guarantee than the implementation provides (for example, non-blocking execution or power-loss
durability). The object or family prefix identifies the owning component.

| Verb or predicate | Meaning |
| --- | --- |
| `initialize` | Initialise a caller-owned object using explicit configuration or documented built-in defaults. |
| `initialize_from_build_profile` | Initialise using the selected YAML hardware profile. |
| `deinitialize` | Release resources belonging to a caller-owned object. |
| `create` / `delete` | Allocate and construct an object / destroy and release an allocated object. |
| `get` / `set` | Retrieve existing state / change a value or setting. |
| `read` / `write` | Read live hardware or stored data / write hardware or stored data. |
| `validate` | Validate inputs and return an error or validation-result code. |
| `is` / `are` / `has` | Return a boolean condition, e.g. `configuration_is_valid`. |
| `probe` | Actively detect hardware. |
| `find` | Locate an item in existing information. |
| `check` | Perform an operational check. |
| `enable` / `disable` | Enable / disable a feature. |
| `start` / `stop` | Begin / end an operation. |
| `reset` | Restore a defined state. |
| `open` / `close` | Open / close a resource or connection. |
| `mount` / `unmount` | Mount / unmount a filesystem. |
| `format` | Produce a formatted representation in a caller-provided buffer or other destination. |
| `calculate` | Perform a calculation. |
| `convert` | Convert between representations. |
| `process` | Perform pending work. |
| `wait` | Wait for an operation or condition. |

Name equivalent operations consistently across hardware backends (for example, `fill_pixels`).
State whether a delay is relative or absolute and whether an operation can block. A staged file
write synchronises data before attempting publication; it does not promise FAT power-loss atomicity.
