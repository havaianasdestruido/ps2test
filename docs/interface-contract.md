# PS2TEST parallel implementation contract

This file is authoritative for parallel work ownership. Do not edit files owned by another task.

## Ownership map

| Area | Owner | Files |
|---|---|---|
| Core/build | Core agent | `Makefile`, `README.md`, `LICENSE`, `src/main.c`, `src/app/*`, `docs/build.md` |
| Graphics/UI | Graphics agent | `src/graphics/*` |
| Analog math | Analog agent | `src/common/diagnostics.*`, `src/common/error_handling.*`, `src/controller/analog_test.*`, `src/controller/circle_test.*`, `tests/test_analog_math.c`, `tests/test_circle_accuracy.c`, `tests/README.md` |
| Buttons/controller | Button agent | `src/controller/controller.*`, `src/controller/button_test.*` |
| Vibration | Vibration agent | `src/controller/vibration_test.*` |
| Memory cards | Memory card agent | `src/storage/memory_card.*`, `src/storage/memory_card_browser.*`, `src/storage/file_viewer.*` |
| HDD | HDD agent | `src/storage/hdd.*`, `src/storage/filesystem_browser.*` |
| Localization/docs/tests | Localization agent | `src/localization/*`, `tests/test_localization.c`, `docs/architecture.md`, `docs/hardware_compatibility.md`, `docs/testing.md` |
| Integration | Main agent | `docs/interface-contract.md`, all files not listed above |

## Interface rules

- Each owner publishes its API in its own header(s).
- Consumers must not edit headers owned by another owner.
- Required interface changes go to the integration owner, who coordinates with the owner.
- Shared `main.c`, `Makefile`, and `AGENTS.md` have exactly one owner each.
- No simulated hardware readings. Missing capability = explicit unavailable/unsupported state.
- Storage defaults read-only. Vibration stops on exit/disconnect/error.
- All user-facing strings must be routed through localization IDs once available.

## Integration sequence

1. Agents implement and commit their disjoint file sets.
2. Integration owner inspects all headers, resolves include/name mismatches in files owned by the integration owner where possible.
3. Interface owner fixes needed mismatches inside owned files.
4. Integration owner runs host tests, `git diff --check`, and PS2SDK build if available.
5. Integration owner documents validation honestly.
