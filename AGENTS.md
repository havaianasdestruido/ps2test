# PS2TEST Agent Instructions

## Project identity

PS2TEST is a PlayStation 2 homebrew diagnostic suite written primarily in C and C++.
The primary target is real PS2 hardware; PCSX2 is a secondary compatibility target.
The application must boot directly into the live dual-analog-stick diagnostic screen.
Never present simulated hardware readings as measured values.

## Authoritative workflow rules

1. Git is mandatory for every change.
2. Inspect this file and the current source before modifying anything.
3. Make logical changes in small commits with conventional prefixes:
   `add:`, `fix:`, `refactor:`, `test:`, `docs:`, `build:`.
4. Do not overwrite existing work without inspection.
5. Run the relevant tests and build checks before committing completed work.
6. Do not claim a feature is implemented, tested, or hardware-verified unless evidence exists.
7. Keep unsupported or unverified functionality explicitly documented.

## Architecture

Platform-specific code is isolated from diagnostic calculations.

- `src/main.c` — PS2 EE entry point and initialization.
- `src/app` — application state, navigation, settings, and main loop.
- `src/controller` — pad acquisition, normalization, calibration, button/analog/circle/vibration diagnostics.
- `src/storage` — memory card and HDD detection, browsing, and read-only file inspection.
- `src/graphics` — renderer, controller diagram, and analog visualizations.
- `src/localization` — stable string IDs and translations for `en`, `ru`, `pt-BR`.
- `src/common` — portable diagnostic math and error utilities.
- `tests` — host-runnable tests for logic that does not require PS2 hardware.
- `docs` — architecture, build, hardware compatibility, and testing notes.

## Coding conventions

- Use C for low-level PS2SDK interfaces and portable diagnostic math.
- Use C++ only where abstractions materially improve a subsystem.
- Keep diagnostic math in hardware-independent modules where practical.
- Use fixed-size types (`int16_t`, `uint8_t`, `uint32_t`) at externally visible boundaries.
- Preserve raw controller readings alongside normalized values.
- Treat default storage behavior as read-only. No format, erase, rename, delete, or write operations are allowed without an explicit opt-in design.
- All user-facing strings must use localization IDs. Do not scatter translated literals through rendering code.
- Keep critical UI inside a conservative title-safe area on a standard PS2 display.
- Avoid dynamic allocation in the input/render hot path.

## Build and validation

The PS2 build requires a working PS2SDK/PS2DEV toolchain with `PS2SDK` and `PS2DEV`
environment variables set. Without that toolchain, compile success and real-hardware
verification cannot be claimed.

Host tests validate only portable logic. They do not validate PS2 hardware access.

Document the distinction between:

- host unit-test success,
- PS2SDK compile/link success,
- PCSX2 testing,
- real-hardware verification.

## Safety requirements

- Memory card diagnostics are read-only by default.
- HDD diagnostics are read-only and must not repartition, reformat, or modify user files.
- Vibration motors must stop on exit, disconnect, and error.
- Unknown/unsupported storage formats must be labeled unsupported, not guessed.
- Drift diagnostics report observed input behavior only; they do not claim a physical cause.
