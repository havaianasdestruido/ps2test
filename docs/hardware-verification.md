# Real-hardware verification procedure

This is a test plan, not verification evidence. Mark a row pass only after the
check is performed on a real PS2 console with observable evidence.

## Prerequisites

- PS2 console, known-good DualShock/DualShock 2 pad, display, and a homebrew
  loader such as wLaunchELF.
- `PS2TEST.elf` built from this repository with PS2SDK configured.
- Optional `PS2TEST.iso`; ISO structure is validated, but disc boot is not.
- Safe way to capture photos, video, or logs.

## Boot steps

1. Build with `make clean && make` in a configured PS2SDK shell.
2. Copy `PS2TEST.elf` to FAT32 USB, memory card, or HDD media readable by the
   homebrew loader.
3. Launch wLaunchELF, browse to `PS2TEST.elf`, and run it.
4. Expected: the EE binary boots directly into the live dual-analog controller
   screen; there is no splash screen and no startup menu.

PCSX2 `Boot ELF...` is a secondary emulator check, not real-hardware evidence.

## Per-screen checks

- **Controller (boot):** port shown; D-pad left/right switches ports; LX/LY/RX/RY
  update only from a connected pad. Disconnected pad = explicitly unavailable,
  never zeroed fake data.
- **Buttons:** press/release every digital and pressure button; event log matches
  physical input; no phantom presses while idle.
- **Analog:** rest, full travel, diagonals, raw/normalized values, deadzone,
  calibration. Measured center only when controller module supplies offsets.
- **Circle:** `CROSS` starts/stops recording, `SQUARE` clears; metrics come only
  from observed samples.
- **Vibration:** `CROSS` pulse, `TRIANGLE` sustained, `CIRCLE` alternate,
  `SQUARE` stop. Motors stop on exit, disconnect, and error.
- **Memory card:** detect slot/card; browse/read-only hex view; no format, erase,
  rename, delete, or write action; unknown format labeled unsupported.
- **HDD:** detect only when capable; browse/read-only hex view; no repartition or
  format; unavailable/unsupported stated explicitly.
- **Localization:** settings language cycles through `en`, `ru`, `pt-BR`; no
  hardcoded mixed strings.
- **Font/title-safe:** glyphs readable, critical text inside title-safe frame;
  record Cyrillic/accented rendering result.

## Safety rules

- Storage is read-only by default.
- Vibration motors stop on exit, disconnect, and error.
- Unknown/unsupported storage formats are labeled unsupported, never guessed.
- Drift reports observed input behavior only, never a physical cause.
- Simulated readings are never presented as measured values.

## Evidence table

| Check | Evidence | Result |
|---|---|---|
| Build artifact identified |  |  |
| Loader boots directly to controller screen |  |  |
| Port switch / disconnect behavior |  |  |
| Buttons / pressure accuracy |  |  |
| Analog axes / deadzone / calibration |  |  |
| Circle record / clear / metrics |  |  |
| Vibration modes + stop behavior |  |  |
| Memory card detect / read-only browse |  |  |
| HDD detect / read-only / unsupported handling |  |  |
| Localization `en` / `ru` / `pt-BR` |  |  |
| Font / title-safe / Cyrillic render |  |  |
| No destructive storage action observed |  |  |
