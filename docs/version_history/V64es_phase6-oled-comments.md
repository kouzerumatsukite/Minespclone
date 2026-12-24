# V64es — Refactor v2 Phase 6, OLED version-tag comments

**Timestamp:** 2026-12-24 22:54 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Refactor v2 Phase 6 for `src/oled/` (D5: keep the reason, drop the tag, keep hardware-fault tags). About 390 tagged comments in 16 files were rewritten by hand-reviewed substitution; comments that only said what changed ("was 140", "moved here in ...") were dropped or shortened.

## Validation
- comment-only diff: comments stripped from the old and new files compare equal for all 16 files; `git diff -w` touches comment text only.
- no firmware build was run (no code lines changed).
