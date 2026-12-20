# Testing PS2TEST

## Validation tiers

Host tests, SDK builds, emulator runs and hardware runs are separate evidence
levels. One does not imply the next.

| Tier | Scope | Current status |
|---|---|---|
| Host unit tests | Portable logic only; no PS2 hardware | **PASS**: analog math, circle accuracy, localization (69 IDs × 3 languages). |
| PS2 source syntax check | All EE sources parsed against real PS2SDK headers | **PASS**: `tools/ps2_syntax_check.sh` with upstream `ps2sdk` headers. Not a compile/link. |
| PS2SDK compile/link | Full EE build produces `PS2TEST.elf` | **PASS** with ps2dev 2018-10-19 toolchain. ELF32 MIPS, statically linked, entry `0x1000d8`. |
| PCSX2 run | Emulator compatibility, host pad mapping | **Not verified.** |
| Real-hardware run | Real pad, storage, video, fonts | **Not verified.** |

Host tests and syntax checks must never be reported as hardware verification.
No simulated reading may be presented as a measured value.

## PS2 source syntax check

`tools/ps2_syntax_check.sh` parses every `src/**/*.c` with `gcc -fsyntax-only`
against PS2SDK headers. It catches API/include and C syntax mistakes when the
cross toolchain is unavailable. It does **not** check MIPS code generation,
linking, runtime behavior, or hardware access.

```sh
PS2SDK_SRC=/path/to/ps2sdk tools/ps2_syntax_check.sh .
```

## Localization host test

Source: `tests/test_localization.c`
Module under test: `src/localization/*`

Build and run (from the repository root, using any C11 compiler):

```sh
gcc -std=c11 -Wall -Wextra -Werror -I. -Isrc \
    tests/test_localization.c \
    src/localization/localization.c \
    src/localization/en.c \
    src/localization/ru.c \
    src/localization/pt_br.c \
    -o tests/bin/test_localization.exe
tests/bin/test_localization.exe
```

On Windows in this workspace the compiler used was:

```
C:\Program Files (x86)\Embarcadero\Dev-Cpp\TDM-GCC-64\bin\gcc.exe
```

Observed output (exit code 0):

```
localization tests: OK (69 ids x 3 languages)
```

### What the test covers

- **All 69 stable string IDs in all 3 languages** (`en`, `ru`, `pt-BR`): every
  ID resolves to a non-`NULL`, non-empty string.
- The six core/app IDs match `PS2TestAppStringId` values from `src/app/app.h`
  (`0x0100`–`0x0105`), preventing silent drift.
- `loc_language_count()` returns 3; `loc_language_id()` returns `en`, `ru`,
  `pt-BR`; `loc_language_name()` is non-empty for each valid index; invalid
  indices return `""`.
- `loc_set_language()` sets a valid language and clamps an invalid one to EN.
- `loc_get()` returns `""` for unknown IDs (`0x0000`, `0xFFFF`).
- `loc_from_settings_language()` maps `0/1/2` to EN/RU/pt-BR and unknown to EN.
- `ps2test_localize()` (the strong core hook) returns the same string as
  `loc_get()` in both EN and pt-BR.
- Translations differ from English where expected (RU and pt-BR `Connected`).

### What the test does NOT cover

- Font/glyph availability for Cyrillic or accented Latin on PS2 hardware or in
  PCSX2. It checks string bytes, not rendering.
- Title-safe layout or any rendering behavior.
- PS2SDK compile/link, PCSX2 execution, or real-hardware input/storage/video.
- Thread safety: the single global language assumes the single-threaded EE
  main loop.

## Adding or changing a string ID

1. Add the stable ID to `LocStringId` in `src/localization/localization.h`.
   Never renumber an existing ID.
2. Add a translation to **all three** tables: `en.c`, `ru.c`, `pt_br.c`.
3. Add the ID to `ALL_IDS` in `tests/test_localization.c`.
4. Rebuild and run the localization test; it must report all IDs for all
   languages.
5. If the ID mirrors a core ID, update `PS2TestAppStringId` in `src/app/app.h`
   through the integration owner and keep the mirror-value assertions in sync.

## Other suites

`tests/test_analog_math.c` and `tests/test_circle_accuracy.c` belong to the
analog-math owner; their build instructions are documented by that owner (the
ownership map reserves `tests/README.md` for that purpose). They validate
portable math only, not hardware access.

Run `git diff --check` before committing any change.
