# V64et — Refactor v2 Phase 6, version-tag comments in src/world

**Timestamp:** 2026-12-24 22:55 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Phase 6 of docs/REFACTOR_V2.md for `firmware/minespclone/src/world/`, with the D5 rule: keep the reason, drop the tag
(`git blame` and `docs/version_history/` keep the when), keep tags that mark a hardware fault. Only comments change.
The R0-R5 residency step names stay where they name a feature.

## Validation
- host: code with comments stripped is identical to the base for every changed file; `bash tests/ui/run.sh` passes.
- firmware compile / hardware: not run (comment-only).
