---
title: Version bump skips .github/
summary: tools/release_bump.py no longer replaces the version placeholder under .github/, so the bump can push again; it failed after PR 63 and PR 64 because a placeholder in static.yml made it edit a workflow file.
---
The version bump has failed on every merge since PR 63. PR 63 left the version placeholder in a comment in `.github/workflows/static.yml`, the bump replaced it there, and GitHub rejected the push: "refusing to allow a GitHub App to create or update workflow `.github/workflows/static.yml` without `workflows` permission". So PR 63 and PR 64 got no version, their fragments stayed in `docs/changes/`, and `MINESPCLONE_VERSION` stayed at V64am.

`tools/release_bump.py` now skips `.github/` when it replaces the placeholder, the same way it skips `.git` and build folders. `docs/changes/README.md` says to write a real ID or plain words in workflow files. The placeholder left in the `static.yml` comment stays as it is; it is only a comment.

Merging this assigns versions to the three waiting fragments. The tool takes them in name order, so the dry run gives V64an to this fix, V64ao to PR 63 and V64ap to PR 64. It writes the last ID into every placeholder, so the comments PR 63 marked with the placeholder will read V64ap rather than V64ao.

This does not fix the nosdk32 Pages build failure since PR 63 (`device_platform.h:725`, `LGFX_ESP8266_ST7735` has no `setWindow`).

## Validation
- `python3 tools/release_bump.py --check`: 3 fragments OK
- `python3 tools/release_bump.py --dry-run`: assigns three IDs and no longer lists `.github/workflows/static.yml` among the replaced files
- `bash tests/cpp/release_bump_test.sh`
