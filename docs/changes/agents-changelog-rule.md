---
title: AGENTS.md and DEVELOPMENT.md follow the changelog fragment workflow
summary: Docs only. AGENTS.md's rules and DEVELOPMENT.md's intro and checklist no longer tell agents to edit docs/CHANGELOG.md, docs/version_history/ or MINESPCLONE_VERSION by hand; they point to docs/changes/ instead.
---
The V64j version workflow assigns IDs on merge, but three older lines still told agents to do it by hand:

- `AGENTS.md` Rules: "When changing code, update `docs/CHANGELOG.md` and add a note under `docs/version_history/`" now says to add a fragment in `docs/changes/` and points to the Version numbers section. The WITA timestamp rule now notes that the workflow writes the entry's merge time.
- `docs/DEVELOPMENT.md` intro: finished work goes in a fragment, which becomes the changelog entry and the version_history note on merge.
- `docs/DEVELOPMENT.md` checklist item 8: no more "bump `MINESPCLONE_VERSION`" or regenerating `docs/MAP.md` by hand.

## Validation
- docs only; `python3 tools/release_bump.py --check` passes, `--dry-run` previews this fragment.
