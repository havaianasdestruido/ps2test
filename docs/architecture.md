# PS2TEST architecture

## Overview

PS2TEST is a PlayStation 2 homebrew diagnostic suite. The primary target is
real PS2 hardware; PCSX2 is a secondary compatibility target. The application
boots directly into the live dual-analog-stick diagnostic screen. No simulated
hardware reading may ever be presented as a measured value.

Platform-specific code is isolated from diagnostic calculations so portable
logic can be unit-tested on a host without a PS2DEV/PS2SDK toolchain.

## Module layout

| Path | Responsibility |
|---|---|
| `src/main.c` | PS2 EE entry point and initialization |
| `src/app` | Application state, navigation, settings, main loop |
| `src/controller` | Pad acquisition, normalization, calibration, button/analog/circle/vibration diagnostics |
| `src/storage` | Memory card and HDD detection, browsing, read-only file inspection |
| `src/graphics` | Renderer, controller diagram, analog visualizations |
| `src/localization` | Stable string IDs and `en` / `ru` / `pt-BR` translation tables |
| `src/common` | Portable diagnostic math and error utilities |
| `tests` | Host-runnable tests for hardware-independent logic |
| `docs` | Architecture, build, compatibility and testing notes |

Ownership is authoritative in `docs/interface-contract.md`. Do not edit files
owned by another task.

## Localization subsystem

### Files

| File | Role |
|---|---|
| `src/localization/localization.h` | Public API, `LocLanguage`, stable `LocStringId` values |
| `src/localization/localization.c` | Language selection, lookup, list API, core hook override |
| `src/localization/en.c` | English table (`LOC_TABLE_EN`) |
| `src/localization/ru.c` | Russian table (`LOC_TABLE_RU`, UTF-8) |
| `src/localization/pt_br.c` | Brazilian Portuguese table (`LOC_TABLE_PT_BR`, UTF-8) |

### Stable string IDs

IDs are fixed across builds and releases. They are grouped by range:

| Range | Group |
|---|---|
| `0x0100`–`0x0105` | Core/app strings (mirror of `PS2TestAppStringId` in `src/app/app.h`) |
| `0x0200`–`0x0206` | Help / navigation |
| `0x0300`–`0x030B` | Settings and menu labels |
| `0x0400`–`0x040D` | Controller labels and state text |
| `0x0500`–`0x0508` | Storage labels and states |
| `0x0600`–`0x0604` | Vibration labels |
| `0x0700`–`0x0703` | Graphics/UI labels |
| `0x0800`–`0x0806` | Results / diagnostics |
| `0x0900`–`0x0904` | Generic errors |

The first six IDs intentionally match `PS2TestAppStringId` byte-for-byte:
`PS2TEST_STR_APP_TITLE` = `0x0100` through `PS2TEST_STR_APP_EXIT_HINT` =
`0x0105`. `tests/test_localization.c` asserts these values so core and
localization cannot silently drift apart.

### API

```c
void        loc_set_language(LocLanguage lang);
LocLanguage loc_get_language(void);
const char *loc_get(uint16_t id);
int         loc_language_count(void);
const char *loc_language_name(int idx);
const char *loc_language_id(int idx);
LocLanguage loc_from_settings_language(int settings_lang);
const char *ps2test_localize(uint16_t string_id);
```

- `loc_set_language` clamps any out-of-range value to `LOC_LANG_EN`.
- `loc_get` looks up `id` in the active table; a missing or `NULL` entry falls
  back to English, and an unknown/invalid ID returns `""`. It never returns
  `NULL`, so callers can print the result directly.
- `loc_language_count/name/id` expose the installed languages for a settings
  screen. Invalid indices return `""`.
- `loc_from_settings_language` maps `SettingsLanguage` numeric values
  (`0` = EN, `1` = RU, `2` = pt-BR) to `LocLanguage`; unknown values fall back
  to EN. This avoids a dependency from localization back into `src/app`.
- `ps2test_localize` is the **strong** definition of the core hook declared in
  `src/app/app.h`. `src/app/app.c` defines a `__attribute__((weak))` no-op
  fallback returning `""`; the strong definition replaces it at link time.
  The signature is identical to the core declaration.

### Lookup flow

```
app / renderer
    -> ps2test_localize(id)        (core hook, strong override)
        -> loc_get(id)
            -> active language table (en / ru / pt-BR)
                -> NULL? fall back to English table
                    -> still NULL / invalid id? return ""
```

### Encoding note

Russian and Brazilian Portuguese strings are UTF-8 encoded (Cyrillic and
accented Latin codepoints). This is **localization data only**. The active
renderer/font pipeline must supply glyphs for those codepoints, or provide an
explicit fallback; otherwise non-ASCII text may be unreadable on real PS2
hardware. Glyph coverage is not verified by host tests. See
`docs/hardware_compatibility.md`.

### Design constraints

- No dynamic allocation. Tables are `const` arrays indexed by integer ID.
- No PS2SDK calls and no hardware access in this module; it is fully host
  testable.
- A single global language variable is used. The PS2 EE main loop is assumed
  single-threaded; the API is not thread-safe.
- All user-facing strings must be referenced by ID. Rendering code must not
  embed translated literals.

## Diagnostic data integrity

- Raw pad boundary values (`PS2TestPadRaw`) are preserved alongside normalized
  values; missing hardware data is never replaced with synthetic readings.
- Storage defaults to read-only. Format, erase, rename, delete and write
  operations require an explicit opt-in design.
- Unknown/unsupported storage formats are labeled unsupported, never guessed.
- Vibration motors stop on exit, disconnect and error.
- Drift diagnostics report observed input behavior only, never a physical cause.

## Validation boundaries

Host unit tests validate portable logic only. They do not validate PS2 hardware
access, glyph rendering, SDK compilation, emulator behavior or real-hardware
behavior. See `docs/testing.md` for the exact tiers and current evidence.
