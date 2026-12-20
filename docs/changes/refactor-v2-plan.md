---
title: Refactor v2 plan (docs only)
summary: Adds docs/REFACTOR_V2.md, a phased plan for restructuring the code layout with a check per phase and agent handoff rules; AGENTS.md and ROADMAP.md point to it. No code changed.
---
Adds `docs/REFACTOR_V2.md`, the plan and agent brief for restructuring Minespclone's layout. It was written from `main` at V64am and changes no code.

The plan has seven phases, one PR each: a CI job for the host tests and firmware section sizes; one entry header for every build; repo root cleanup and committed build output out of git (Pages builds it); firmware files moved into `src/<area>/` folders; the five largest headers split along their existing function groups; file-scope globals grouped per module; and version-tag comments rewritten to keep the reason without the tag. Pure-move phases are checked by identical section sizes and identical bare-metal `.bin` hashes, since no firmware file uses `__FILE__` or `__LINE__`.

Seven owner decisions (D1–D7) are listed in the doc and still open.

`AGENTS.md` (Read this first, item 5) and `docs/ROADMAP.md` (new "Refactor v2" section) point to the plan.

## Validation
- docs only; `python3 tools/release_bump.py --check` and `--dry-run`
