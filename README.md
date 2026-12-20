# PS2TEST

PlayStation 2 homebrew diagnostic suite. The primary target is real PS2
hardware; PCSX2 is a secondary compatibility target.

The EE binary boots **directly into the live dual-analog-stick controller
diagnostic screen**. There is no splash screen and no startup menu.

## Current status

Implemented modules:

- PS2SDK EE `Makefile` and `src/main.c` entry point;
- application loop, navigation, settings and eight screens;
- PS2 draw-library renderer with embedded Noto Sans 8x8 glyphs for
  English, Russian and Portuguese text;
- live pad acquisition for ports 0/1, pressure mode when supported, button
  event log, analog normalization, dead zones, drift and circle accuracy;
- libpad vibration discovery, patterns and guaranteed stop;
- read-only memory card detection, directory browser and hex viewer;
- capability-dependent read-only HDD/PFS detection, browser and hex viewer;
- centralized `en` / `ru` / `pt-BR` localization.

No simulated hardware readings are produced. Unsupported or unavailable
features are reported as such.

Validation status: host portable tests pass. PS2SDK compile/link passes with
the ps2dev 2018-10-19 toolchain, producing a valid statically linked MIPS
ELF32 `PS2TEST.elf`. PCSX2 run and real-hardware verification remain
**not performed**. See `docs/build.md`, `docs/testing.md`, and
`docs/hardware-verification.md` for details.

## Layout

| Path | Purpose |
|---|---|
| `src/main.c` | EE entry point and PS2SDK subsystem initialization |
| `src/app` | Application state, main loop, navigation, settings |
| `src/controller` | Pad acquisition and controller diagnostics (separate owner) |
| `src/graphics` | Renderer and analog visualizations (separate owner) |
| `src/storage` | Read-only memory card / HDD inspection (separate owner) |
| `src/localization` | Stable string IDs and `en` / `ru` / `pt-BR` translations |
| `src/common` | Hardware-independent diagnostic math and error utilities |
| `tests` | Host-runnable tests for portable logic only |
| `docs` | Build, architecture, compatibility and testing notes |

Ownership is defined in `docs/interface-contract.md`.

## Screens and controls

Eight screens: controller (boot), buttons, analog, circle, vibration,
storage, settings and help. Global controls:

| Input | Action |
|---|---|
| `START` + `SELECT` (held) | Exit the diagnostic loop |
| `L1` / `R1` | Previous / next screen |
| D-pad left / right | Previous / next controller port |

Screen-specific controls:

| Screen | Input | Action |
|---|---|---|
| Settings | D-pad up/down | Select setting |
| Settings | `CROSS` / `SQUARE` | Change setting / cycle language |
| Circle accuracy | `CROSS` | Start or stop recording |
| Circle accuracy | `SQUARE` | Clear trajectory |
| Vibration | `CROSS` / `TRIANGLE` | Pulse / sustained |
| Vibration | `CIRCLE` / `SQUARE` | Alternate / stop |
| Storage | D-pad up/down, `CROSS` | Navigate, enter or open |
| Storage | `CIRCLE` / `SQUARE` | Back / refresh |
| Storage | `L3` | Switch memory card / HDD view |

Settings include language, title-safe framing, raw-value display, selected
port, analog calibration mode (nominal vs measured center) and a 0–40%
radial deadzone. Measured calibration is only used when the controller module
supplies offsets; no offset is fabricated.

## Safety

- Memory card and HDD diagnostics are read-only by default.
- Vibration is stopped on exit, disconnect and error.
- Unknown or unsupported storage formats are reported as unsupported.
- Drift diagnostics describe observed input behavior, not physical causes.

## Build

See `docs/build.md`. In short, with `PS2SDK` and `PS2DEV` set:

```sh
make
```

produces `PS2TEST.elf` in the repository root. No bootable ISO was produced;
no ISO tool was available in this workspace. The ELF is directly launchable
from a homebrew loader or PCSX2 `Boot ELF...`.

## License

PS2TEST source: MIT. See `LICENSE`.
Embedded glyph data is generated from Noto Sans Regular (SIL Open Font
License); see `assets/fonts/NotoSans-LICENSE.txt` and `tools/gen_font.ps1`.
