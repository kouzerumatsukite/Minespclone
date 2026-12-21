---
title: Refactor v2 review fixes (base engine, Windows executables, firmware comparison)
summary: CI builds the base engine.wasm for the cross-version and parity tests, a new Windows workflow builds real desktop .exe files, and the nosdk8266 job compares the firmware with the base build (required with the pure-move label).
---
Fixes from the review of Refactor v2 Phases 0–2 (PRs 75, 76, 87).

**JavaScript version checks compared the engine with itself.** `tests/javascript/run.sh` read the base `web/engine.wasm` from the base commit. Phase 2 took that file out of git, so the script fell back to the fresh build and `cross_version_test.js`, `diagnostic_rgb888_test.js`, `v60d/e_parity_test.js` and `visit_rgb_test.js` compared the engine with itself. The JavaScript job now builds `engine.wasm` from the PR's base commit in a worktree and passes its path; `run.sh` takes a file path or a git ref, and with `REQUIRE_BASE_ENGINE=1` (set in CI) it fails instead of falling back. Local runs without a base still work and print a warning.

**Desktop .exe artifacts were Linux programs.** The `desktop-artifacts` job built with `g++` on Ubuntu, so the uploaded `.exe` files were Linux binaries, and it only ran on pull requests. The new `.github/workflows/desktop-windows.yml` builds the three programs with MSYS2 UCRT64 on Windows on pushes to `main`, pull requests that touch the desktop or firmware code, and by hand, copies the UCRT64 DLLs they load, runs the native smoke test, and uploads `minespclone-desktop-windows`. The Linux job stays as a compile check without an upload.

**Firmware comparison for pure moves.** `tools/fw_compare.py` compares every loadable section of two nosdk8266 ELF files (size and bytes, extracted with `objcopy`, so paths and debug data do not count). The `nosdk8266 IRAM` job builds the base commit the same way and posts the comparison; with the `pure-move` label on the PR, any difference fails the job. The workflow now also runs on `labeled` / `unlabeled`. `docs/REFACTOR_V2.md` Phases 3 and 4 use it as their check.

**Docs.** `docs/REFACTOR_V2.md` status and progress table (Phases 1 and 2 merged in V64ba and V64bi, PRs 76 and 87), a path typo in a `tools/fw_sizes.py` comment, and `desktop/README.md` (where to download the Windows programs).

## Validation
- `tools/fw_compare.py`: two nosdk8266 builds of the same commit from different checkout paths are identical; changing one initial value in `engine_state.h` reports `.data` as different and fails with `--require-identical`
- `bash tests/javascript/run.sh <base engine.wasm>` with an engine built from `main`
- `bash tests/ui/run.sh`, `bash tests/cpp/run.sh`
- Windows workflow: runs on this PR (not run locally)
