# Hardware compatibility and validation status

## Targets

| Target | Status | Notes |
|---|---|---|
| Real PlayStation 2 (EE) | Primary target | Intended runtime. Not verified in this workspace. |
| PCSX2 | Secondary compatibility target | Useful for input mapping checks; PCSX2 behavior is not evidence of real-hardware behavior. Not verified. |
| Host (unit tests) | Development/validation only | Runs portable logic without PS2SDK or hardware. Passing here proves nothing about the targets above. |

The application must boot directly into the live dual-analog-stick diagnostic
screen. Never present simulated hardware readings as measured values. A missing
capability is reported as unavailable/unsupported, never inferred from zeroed
data or a guessed format.

## Localization on PS2 hardware

The localization module is pure data plus integer lookup. It performs no
PS2SDK calls, no pad I/O, no storage I/O and no rendering. Therefore host tests
can fully validate ID coverage, table completeness and language selection —
but **not** how text looks on screen.

### UTF-8 glyph requirement

`ru.c` contains Cyrillic and `pt_br.c` contains accented Latin text, both
UTF-8 encoded. On real hardware the active renderer/font pipeline must:

- provide glyphs for every codepoint used, or
- apply an explicit, documented fallback for unsupported codepoints.

If neither is true, non-ASCII strings may render as blanks, boxes or garbage.
**Glyph coverage has not been verified** on real hardware or in PCSX2. The
English table is ASCII-only and is the safe baseline. This is a rendering
requirement on the graphics owner, not a claim made by the localization data.

### Title-safe area

Critical UI must stay inside a conservative title-safe area on a standard PS2
display. `LOC_STR_UI_TITLE_SAFE_ON` / `OFF` and
`LOC_STR_SETTINGS_TITLE_SAFE` label that setting; they do not implement it.
Layout verification is out of scope for the localization module.

## Safety behavior (contractual, not verified here)

- Memory card diagnostics are read-only by default.
- HDD diagnostics are read-only and must not repartition, reformat or modify
  user files.
- Vibration motors must stop on exit, disconnect and error.
- Unknown/unsupported storage formats are labeled unsupported, not guessed.
- Drift diagnostics report observed input behavior only, not a physical cause.

These are required behaviors owned by other modules. They are listed here as
requirements, not as verified results.

## Validation tiers

Report these separately. Passing one level does **not** imply the next.

| Tier | What it proves | Current evidence |
|---|---|---|
| Host unit tests | Portable diagnostic math and localization data/API only; no PS2 hardware access | **Localization: PASS** — `localization tests: OK (69 ids x 3 languages)` on MinGW GCC with `-Wall -Wextra -Werror`. Other modules: see `docs/testing.md` and their owners. |
| PS2SDK compile/link | Sources build into a valid `PS2TEST.elf` | **Not verified here.** No `PS2SDK`/`PS2DEV` toolchain is configured in this workspace. |
| PCSX2 run | Emulator compatibility and pad input mapping | **Not verified.** |
| Real-hardware run | Actual pad, storage, video and font behavior | **Not verified.** |

`docs/build.md` documents the toolchain and build command. No compile success,
emulator run or hardware verification is claimed by this document.
