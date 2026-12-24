---
title: Refactor v2 Phase 3, firmware moved into src folders
summary: Pure move of the 76 firmware headers into firmware/minespclone/src/<area>/ (core, world, render, oled, ui, log, net, usb, app); only include paths and scripts changed. nosdk8266 loadable sections are identical to the base build.
---
Refactor v2 Phase 3 (see docs/REFACTOR_V2.md). Folder names follow the suggestion in D1.

- Commit 1 is `git mv` only. Commit 2 rewrites `#include` lines (relative to the including file inside `src/`), the paths in ports, tests, tools, workflows and docs, `tools/paths.py`, `tools/gen_code_map.py` and the grep globs in `tests/ui/run.sh`.
- New files placed by purpose: `surface_pool.h`, `r55_live_batch.h`, `region_*.h` in `world/`; `view_distance.h`, `iram_tiers.h` in `core/`; `renderer_hsweep.h`, `renderer_ysweep_region.h` in `render/`. `iram_tier2.ld` and `iram_tier3.ld` stay in `firmware/minespclone/` next to the build scripts that read them.

## Validation
- source: moved with `git mv`, history follows.
- nosdk8266 build, same compiler and timestamp: `tools/fw_compare.py --require-identical` reports every loadable section identical.
- WASM render lab build (`scripts/build-wasm.sh`) compiles.
- host tests: see the PR description.
- Arduino, nonos8266, nosdk32, ESP32 builds and hardware: not run.
