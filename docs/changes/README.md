# Changelog fragments

A pull request does **not** choose a version number. It adds one file here instead, and the
`Version bump` workflow (`.github/workflows/version-bump.yml`, running `tools/release_bump.py`) gives it
the next ID when the PR is merged into `main`. Two open PRs never edit the same lines, so merging one
no longer forces the others to be renumbered.

## What a PR does

1. Add `docs/changes/<short-name>.md` (letters, digits, `-`, `_`; the name becomes part of the
   version_history file name):

   ```
   ---
   title: Grey Settings in the ordinary menu
   summary: One or two lines for docs/CHANGELOG.md (what changed and how it was checked).
   ---
   The full note. It becomes docs/version_history/<ID>_<short-name>.md, under a heading
   "# <ID> — <title>" and the merge timestamp, so start with the text, not a heading.

   ## Validation
   - host tests: ...
   - firmware compile: ...
   ```

   Optional header line `version: V64a` sets the ID instead of the next one (use it only to start a
   new series; the IDs after it continue from there: V64b, V64c, ...).

2. Do **not** edit `MINESPCLONE_VERSION` in `firmware/minespclone/src/core/firmware_version.h`, the top of
   `docs/CHANGELOG.md`, or the `Last updated` / `Version` lines of `docs/DEVELOPMENT.md`.
   The rest of `DEVELOPMENT.md` (tables, open issues) is still edited in the PR as before.

3. Where code or docs need the new version ID (a comment like `// V63ib: ...`, a cache-busting
   `?v=` query), write the placeholder `VNEXT`. The workflow replaces every `VNEXT` in the tree
   with the assigned ID, except under `.github/`: the workflow may not push changes to workflow files, so
   write a real ID or plain words there.

4. No need to regenerate `docs/MAP.md` or `docs/MAP-TREE.md` in the PR: their timestamps and line numbers make
   them conflict between PRs, and the workflow regenerates both after every merge.

5. `bash tests/ui/run.sh` (and the PR check) runs `python3 tools/release_bump.py --check`, which
   validates every fragment.

## What the workflow does on main

For each fragment, oldest first: next ID (V63ia → V63ib … V63iz → V63ja), note in
`docs/version_history/`, entry on top of `docs/CHANGELOG.md` with the merge time in WITA, bumped
`MINESPCLONE_VERSION`, `DEVELOPMENT.md` header lines, `VNEXT` replaced, fragment deleted,
`docs/MAP-TREE.md` and `docs/MAP.md` regenerated. Then it commits as `github-actions[bot]` and pushes to `main`, and the
Pages deploy runs after it. A push without fragments (for example a direct commit that bumped the
version by hand) changes nothing.

Try it locally without changing anything: `python3 tools/release_bump.py --dry-run`.
