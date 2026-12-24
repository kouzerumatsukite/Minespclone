# V64ew — Refactor v2 Phase 6, version-tag comments in src/ui

**Timestamp:** 2026-12-24 23:06 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Rule D5 from docs/REFACTOR_V2.md: keep the reason, drop the tag. `git blame` and `docs/version_history/` still say when.
About 300 tagged comments in `src/ui/` were reviewed by hand. Comments that only said what changed ("was 384 B", "moved here", the keyboard History list) were deleted.

Kept tags (hardware faults, for `docs/HARDWARE_LESSONS.md`):
- `keyboard_layout.h` (flash 16-bit read): `pgm_read_word` faulted at boot in V63aq and again in V63bx (Exception 9, backspace icon).
- `menu_database.h` (`menuDatabaseReadU16`): Exception 3 (LoadStoreError) on a 16-bit table read, V63ak..V63ap hardware capture.
- `device_ui_oled.h` (special screens): the V63dv capture showed 576 B of stack left in the saved-log viewer.

## Validation
- Level 1/2: the code-only diff (comments and trailing blanks removed) is identical to the base for all 18 files; `tests/ui/run.sh` passes.
- Not compiled for firmware; no code line changed.
