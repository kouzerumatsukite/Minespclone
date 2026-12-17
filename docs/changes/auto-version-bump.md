---
title: Version IDs assigned on merge (changelog fragments + Version bump workflow)
summary: PRs no longer pick a version number: each adds docs/changes/<name>.md, and .github/workflows/version-bump.yml (tools/release_bump.py) assigns the next ID on merge, writes the changelog entry and version_history note, bumps MINESPCLONE_VERSION and the DEVELOPMENT.md header, replaces the ID placeholder and regenerates MAP.md. Pages deploy now runs after it. Tools and CI only; firmware code unchanged.
---
The owner asked for this on 2026-12-17: every merge left the other open PRs conflicting on the same version lines
(`MINESPCLONE_VERSION`, the top of `CHANGELOG.md`, the `DEVELOPMENT.md` header), and each renumbering cost a
Claude task run (V63ia alone was written as V63gz, V63hd, V63hw and V63hy first).

## What changed

- `docs/changes/README.md`: the fragment format. A fragment has a `title:`, a `summary:` (the CHANGELOG lines),
  an optional `version:` to start a new series such as V64a, and a body that becomes the version_history note.
- `tools/release_bump.py`: assigns IDs (V63ia → V63ib … V63iz → V63ja; V64 → V64a), oldest fragment first;
  writes `docs/version_history/<ID>_<name>.md` and the CHANGELOG entry with the merge time in WITA; bumps
  `firmware_version.h`; updates `Last updated` and `Version` in `DEVELOPMENT.md` (the new ID's entry goes in front
  of the existing chain, `**NEW** (OLD + title; OLD: ...`); replaces the ID placeholder in the tree; deletes the fragment.
  `--check` validates fragments, `--dry-run` prints the plan.
- `.github/workflows/version-bump.yml`: on every push to `main`, runs the script, regenerates `docs/MAP.md`,
  commits as `github-actions[bot]` and pushes (rebases and retries if `main` moved). No fragments: nothing happens,
  so direct commits with a hand bump still work.
- `.github/workflows/changes-check.yml`: on PRs, validates fragments, shows the ID the PR would get, fails if the PR
  edits the `MINESPCLONE_VERSION` line, warns when no fragment is present.
- `.github/workflows/static.yml`: Pages deploy runs after the Version bump workflow (`workflow_run`) instead of on
  push, so the site is built with the assigned version. (Pushes made with `GITHUB_TOKEN` start no workflows.)
- `tests/ui/run.sh`: runs `release_bump.py --check`. `tests/cpp/release_bump_test.sh`: the script on a scratch copy.
- `AGENTS.md`, `DEVELOPMENT.md` §6: the new rule.

## Validation

- Host: `tests/cpp/release_bump_test.sh` (ID sequence incl. z → aa and V64 → V64a, two fragments in one push,
  `version:` override, placeholder replacement, bad fragments rejected); a dry run and a real run on a copy of main.
- GitHub Actions: not run yet. The first merge (this PR) is the first real run: it should give this change the next ID
  and push one `[version-bump]` commit, followed by a Pages deploy.
- Firmware, native, WASM: unchanged.

## Notes

- If the repository's Actions settings cap `GITHUB_TOKEN` at read-only for every workflow, the push step fails;
  then allow "Read and write permissions" under Settings > Actions > General > Workflow permissions.
- Open PRs 10 and 11 (V64a–V64g) still carry their own version edits; convert them to fragments (with `version: V64a`
  on the first) when they are next updated.
