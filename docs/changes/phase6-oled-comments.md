---
title: Refactor v2 Phase 6, OLED version-tag comments
summary: Comment-only cleanup of firmware/minespclone/src/oled/; version tags dropped from comments, reasons kept, two hardware-fault tags kept. No code lines changed.
---
Refactor v2 Phase 6 for `src/oled/` (D5: keep the reason, drop the tag, keep hardware-fault tags). About 390 tagged comments in 16 files were rewritten by hand-reviewed substitution; comments that only said what changed ("was 140", "moved here in ...") were dropped or shortened.

## Validation
- comment-only diff: comments stripped from the old and new files compare equal for all 16 files; `git diff -w` touches comment text only.
- no firmware build was run (no code lines changed).
