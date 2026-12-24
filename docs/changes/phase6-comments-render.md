---
title: Refactor v2 Phase 6, version-tag comments in src/render
summary: Comment-only cleanup in firmware/minespclone/src/render (reason kept, version tag dropped, hardware-fault tags kept); code lines identical.
---
Phase 6 of docs/REFACTOR_V2.md for `firmware/minespclone/src/render/`, with the D5 rule: keep the reason, drop the tag
(`git blame` and `docs/version_history/` keep the when), keep tags that mark a hardware fault. Only comments change.
The R0-R5 residency step names stay where they name a feature.

## Validation
- host: code with comments stripped is identical to the base for every changed file; `bash tests/ui/run.sh` passes.
- firmware compile / hardware: not run (comment-only).
