# V64eu — Refactor v2 Phase 6, version-tag comments in src/render

**Timestamp:** 2026-12-24 22:56 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Phase 6 of docs/REFACTOR_V2.md for `firmware/minespclone/src/render/`, with the D5 rule: keep the reason, drop the tag
(`git blame` and `docs/version_history/` keep the when), keep tags that mark a hardware fault. Only comments change.
The R0-R5 residency step names stay where they name a feature.

## Validation
- host: code with comments stripped is identical to the base for every changed file; `bash tests/ui/run.sh` passes.
- firmware compile / hardware: not run (comment-only).
