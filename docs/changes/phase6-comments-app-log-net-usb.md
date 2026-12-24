---
title: Refactor v2 Phase 6 - version-tag comments in app, log, net, usb, and shared rules
summary: Drops the version tag from 188 comments in src/app, src/log, src/net and src/usb and keeps the reason. Adds the new-comment rule to AGENTS.md, docs/HARDWARE_LESSONS.md and the Phase 6 progress rows. Firmware is comment-only.
---
Phase 6 of `docs/REFACTOR_V2.md` for `src/app/`, `src/log/`, `src/net/` and `src/usb/` (rule D5: keep the reason, drop the tag, keep hardware-fault tags). `git blame` and `docs/version_history/` still say when.

- 190 comment lines reviewed by hand after a first mechanical pass; comments that only said what changed ("was 384 B", "moved here in ...") were reworded or dropped.
- Kept as `Hardware fault V63hx:` (OLED SCL on GPIO12 taken by `SPI.begin()` on the dual wiring): `device_platform.h` (`displayReclaimOledPins`) and its call in `device_app.h`. For `docs/HARDWARE_LESSONS.md`.
- EEPROM layout comments keep the byte map (+16 ... +25) without the version tags.

## Validation
- Level 2 (host): `tests/ui/run.sh` passes. Level 1 check: every changed line differs only after its `//`; line count per file unchanged (MAP.md line numbers stay valid).
- Not compiled for a board here; the code part of every line is unchanged, so firmware is expected identical. Not flashed.

## Shared files
- `AGENTS.md`: new comments explain why, not when; hardware-fault exception.
- `docs/HARDWARE_LESSONS.md`: kept fault tags from PRs 194, 195, 198 and 199.
- `docs/REFACTOR_V2.md`: D5 resolved, Phase 4 and 6 rows.
