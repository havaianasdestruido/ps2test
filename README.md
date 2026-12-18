# PS2TEST

PlayStation 2 homebrew diagnostic suite. The primary target is real PS2
hardware; PCSX2 is a secondary compatibility target.

The EE binary boots **directly into the live dual-analog-stick controller
diagnostic screen**. There is no splash screen and no startup menu.

## Current status

This repository is being assembled in parallel. The core baseline in this
commit provides:

- the PS2SDK EE `Makefile` producing `PS2TEST.elf`,
- the EE entry point (`src/main.c`) with RPC initialization, `SIO2MAN`/`PADMAN`
  loading and pad ports 0 and 1 opened,
- the application loop, navigation and settings modules (`src/app`),
- build documentation (`docs/build.md`).

Diagnostic, graphics, storage and localization modules are owned separately.
Until those modules are linked, the core uses weak no-op fallbacks and reports
capabilities as **unavailable**. No simulated hardware readings are produced.

Nothing in this baseline has been compiled with PS2SDK, run in PCSX2 or
verified on real hardware. See `docs/build.md` for the validation levels.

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

Eight screens are available: controller (boot), buttons, analog, circle,
vibration, storage, settings and help. Buttons use the PS2SDK `PAD_*` bits and
are read from the currently selected pad port:

| Input | Action |
|---|---|
| `START` + `SELECT` (held) | Exit the diagnostic loop |
| `L1` / `R1` | Previous / next diagnostic screen |
| D-pad left / right | Previous / next controller port |
| D-pad up / down | Previous / next settings item |
| `CROSS` | Apply highlighted settings item |
| `TRIANGLE` | Toggle raw / normalized value display |
| `SQUARE` | Cycle language (`en`, `ru`, `pt-BR`) |
| `CIRCLE` | Toggle conservative title-safe framing |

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

produces `PS2TEST.elf` in the repository root.

## License

MIT. See `LICENSE`.
