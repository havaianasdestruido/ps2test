# Building PS2TEST

## Toolchain

The EE build requires a working PS2DEV/PS2SDK installation. Set these
environment variables before invoking `make`:

- `PS2DEV` — root of the PS2 development toolchain (contains `ee/bin`).
- `PS2SDK` — root of the PS2SDK (must contain `samples/Makefile.pref` and
  `samples/Makefile.eeglobal`).

Windows:

```bat
set PS2DEV=C:\ps2dev
set PS2SDK=%PS2DEV%\ps2sdk
set PATH=%PS2DEV%\ee\bin;%PATH%
make
```

POSIX:

```sh
export PS2DEV=/opt/ps2dev
export PS2SDK="$PS2DEV/ps2sdk"
export PATH="$PS2DEV/ee/bin:$PATH"
make
```

If `PS2SDK` is unset, the `Makefile` fails early with an explicit message.

## Build

From the repository root:

```sh
make
```

This produces `PS2TEST.elf`. The `Makefile` discovers `*.c` and `*.cpp` files
at the top level of each directory listed in `EE_SRC_DIRS` (`src`, `src/app`,
`src/common`, `src/controller`, `src/graphics`, `src/localization`,
`src/storage`); add a directory there when a new module is introduced.

Preprocessor defines passed to every EE compile unit:

```
-D__PS2__ -DPS2 -DNEWLIB_PORT_AWARE
```

Link libraries are:

```
-lpad -ldraw -lgraph -lmath3d -lpacket -ldma -lfileXio -lpatches -lmc -lhdd -lm -lc
```

Clean with `make clean` (provided by `Makefile`).

## Running

- **Real hardware:** copy `PS2TEST.elf` to a memory card, USB device or HDD and
  launch it with a homebrew loader (for example wLaunchELF). The application
  boots directly into the controller diagnostic screen; there is no splash or
  menu.
- **Bootable ISO:** run `make iso` with `genisoimage` (or set `ISO_TOOL` to a
  compatible `mkisofs`). This stages `BOOT.ELF` plus `SYSTEM.CNF` and writes
  `PS2TEST.iso`. ISO structure was validated with `genisoimage 1.1.11` and
  `isoinfo`; actual PS2 boot from disc remains unverified.
- **PCSX2:** use `System > Boot ELF...` and select `PS2TEST.elf`. Configure
  PCSX2 pad mapping so host input reaches the virtual pads.

PCSX2 input is not evidence of real-hardware behavior.

## Validation levels

Report these separately; one does not imply the next:

| Level | What it proves | Current state |
|---|---|---|
| Host unit tests | Portable diagnostic math only; no PS2 hardware access | Pass: analog, circle, localization |
| PS2SDK compile/link | Source builds into a valid `PS2TEST.elf` | **PASS** with ps2dev 2018-10-19 toolchain: `PS2TEST.elf`, MIPS ELF32, statically linked |
| ISO structure | `SYSTEM.CNF` and `BOOT.ELF` present in ISO 9660 image | **PASS** with `genisoimage 1.1.11`; bootability not verified |
| PCSX2 run | Emulator compatibility and input mapping | **Not verified** |
| Real-hardware run | Actual pad, storage and video behavior | **Not verified** |

Validation evidence for this change:

- `git diff --check` passed.
- Host tests pass: analog math, circle accuracy, localization (69 IDs × 3
  languages).
- PS2 source syntax check passes against upstream PS2SDK headers.
- `make clean && make` passes with the ps2dev 2018-10-19 toolchain, producing
  `PS2TEST.elf` (MIPS ELF32, statically linked).
- ISO structure check passes; real PS2 boot from disc, PCSX2, and real-hardware
  behavior remain unverified.

No simulated readings may be presented as measured values. A missing module is
reported as unavailable, never inferred from a guessed format or zeroed data.

## Core integration contract

`docs/interface-contract.md` defines ownership but no function signatures yet.
Until it does, the core publishes these hooks in `src/app/app.h`. Each has a
weak no-op fallback in `src/app/app.c`, so the baseline links standalone. A
strong definition in the owning module replaces the fallback at link time.

| Hook (owner) | Contract |
|---|---|
| `void ps2test_controller_init(PS2TestAppState *state)` | Initialize pad diagnostics. Call `app_mark_module(state, PS2TEST_MODULE_CONTROLLER)` on success. |
| `void ps2test_controller_poll(uint8_t port, PS2TestPadRaw *raw, uint8_t *connected)` | Fill `raw` with observed pad bytes and set `connected`; never synthesize readings. |
| `void ps2test_controller_feed(uint8_t port, const PS2TestPadRaw *raw, uint8_t connected)` | Consume one frame of raw data for button/analog/circle/drift diagnostics. |
| `void ps2test_vibration_stop(uint8_t port)` | Stop motors. Called on disconnect and at shutdown; also call on error. |
| `void ps2test_graphics_init(PS2TestAppState *state)` | Initialize renderer; mark `PS2TEST_MODULE_GRAPHICS` on success. |
| `void ps2test_graphics_render(const PS2TestAppState *state)` | Draw the current screen once per frame inside title-safe bounds. |
| `const char *ps2test_localize(uint16_t string_id)` | Translate a `PS2TestAppStringId` (or module-owned ID) into the active language. |

Fallback behavior: raw values stay zero, `connected` stays `0`, rendering is a
no-op and localization returns an empty string. This is an explicit
unavailable state, not a measurement.

Other expected interfaces, to be confirmed by the integration owner:

- Localization owns stable string IDs. Core IDs are `PS2TEST_STR_APP_TITLE`,
  `PS2TEST_STR_APP_PORT`, `PS2TEST_STR_APP_CONNECTED`,
  `PS2TEST_STR_APP_DISCONNECTED`, `PS2TEST_STR_APP_UNAVAILABLE` and
  `PS2TEST_STR_APP_EXIT_HINT` (`0x0100` upward).
- Settings exposes `en`, `ru` and `pt-BR` via `SettingsLanguage`; localization
  should use `settings_language_code()` when selecting its table.
- Storage modules must remain read-only by default and mark
  `PS2TEST_MODULE_STORAGE` only when detection succeeds.

## Application screens and settings

The app exposes eight screens (`PS2TestScreen` in `src/app/app.h`). The ELF still
boots directly into `PS2TEST_SCREEN_CONTROLLER`, the live dual-analog view:

0. `CONTROLLER` — live dual-analog overview (boot screen)
1. `BUTTONS` — digital buttons and pressure
2. `ANALOG` — analog axes and drift
3. `CIRCLE` — circle accuracy
4. `VIBRATION` — rumble actuators
5. `STORAGE` — read-only memory card / HDD
6. `SETTINGS` — language and calibration preferences
7. `HELP` — controls reference

Navigation is edge-triggered from PS2SDK `PAD_*` button bits in
`src/app/navigation.c`: `L1`/`R1` cycle screens, D-pad left/right switch pad
port, D-pad up/down select a settings item, `CROSS` applies it, `TRIANGLE`
toggles raw values, `SQUARE` cycles language, `CIRCLE` toggles title-safe
framing, and held `START`+`SELECT` exits.

Settings preferences (`src/app/settings.h`) cover `en`/`ru`/`pt-BR` language,
title-safe framing, raw-value display, selected port, analog calibration mode
(nominal center vs measured offsets) and a 0–40% radial deadzone. Changing the
language calls `loc_set_language()`. Calibration never invents an offset: when
measured offsets are unavailable the nominal center is used and the capability
is shown as unavailable by the owning module.

## Interfaces still needed from other owners

The core keeps its weak no-op hooks in `app.h`. Strong definitions are still
expected for: `ps2test_controller_init/poll/feed` (controller module exposes a
different `ps2c_*` API), `ps2test_graphics_init/render` (graphics module exposes
`renderer_*`), and `ps2test_localize` (localization exposes `loc_get()` but does
not yet define the hook). Screen rendering for all eight screens and the label
IDs for new settings (calibration/deadzone/help) are owned by graphics and
localization; the core only tracks state and navigation.

## Safety notes

- Memory card and HDD diagnostics never format, erase, rename, delete or write
  without an explicit opt-in design.
- Vibration motors stop on exit, disconnect and error.
- Unknown or unsupported storage formats are labeled unsupported.
- Drift diagnostics describe observed input behavior only, not physical causes.
