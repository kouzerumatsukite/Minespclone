---
title: Package zipped ELF and MAP symbols with prebuilt firmware
summary: Bundle compressed .elf + .map symbol archives alongside every prebuilt firmware .bin in .github/workflows/static.yml and index them in web/prebuilt/manifest.json.
---
Updates `.github/workflows/static.yml` so every prebuilt firmware build publishes a paired `<stem>.zip` archive (`ZIP_DEFLATED`, compression level 9) containing `<stem>.elf` and `<stem>.map` alongside the `.bin`:

- **Build jobs (`build-nosdk8266`, `build-nonos8266`, `build-arduino-esp8266`, `build-arduino-esp32`, `build-arduino-esp32-core2`, `build-nosdk32`)**: zip each target's `.elf` and `.map` into `<stem>.zip` and upload `*.zip` in workflow artifacts alongside `*.bin`. For PlatformIO builds without a linker map, generate a demangled GNU-ld-compatible `.map` via `*-nm -C -n` before zipping.
- **`deploy` job**: copy version-prefixed `.zip` archives into `web/prebuilt/` alongside each `.bin` and record `"symbols"`, `"symbols_size"`, and `"symbols_sha256"` in `web/prebuilt/manifest.json`.

## Validation
- **Source & docs written:** `.github/workflows/static.yml`, `docs/changes/prebuilt-symbol-zips.md`.
- **Host checks:** `python3 tools/release_bump.py --check` and `--dry-run` run locally; full workflow builds will run in GitHub Actions on push/merge.
- **Hardware:** not applicable (CI packaging change only).
