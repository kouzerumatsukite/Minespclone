# V64en — Refactor v2 Phase 4: split oled_2bit_core.h

**Timestamp:** 2026-12-24 14:02 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

`firmware/minespclone/src/oled/oled_2bit_core.h` (1,231 lines) is cut along the seams in `docs/REFACTOR_V2.md`
Phase 4. Each piece reopens `namespace oled2`; code order, `static`, `OLED2_ISR` and `PROGMEM` are untouched, so
the translation unit sees the same code in the same order. No version, behaviour or IRAM change.
`tools/gen_code_map.py` lists the four new files.

## Validation
- source written, host tests, OLED preview pictures: see the PR description.
- not flashed on hardware.
