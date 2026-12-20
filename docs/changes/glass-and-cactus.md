---
title: See-through glass in all renderers and generator v8 desert cacti
summary: Cutout glass transparency across HDDA, V-Sweep, and Plane Sweep SoA/AoS (plus consolidating WORLD_H_CONST ray-tracer templates to save flash/IRAM), and procedural 1-3 block desert cacti in generator v8.
---
Completes the two behaviors left deferred in V63hk (`BLOCK_GLASS` = 14, `BLOCK_CACTUS` = 15):

### See-through glass (`firmware/minespclone/renderer.h`)
- Added `GLASS_PANE_PAL = 25` and out-of-line `glassFaceHidden()` so cutout transparency works across all four renderers (`traceRaySpecialized`, `sweepColumn`, `renderPlaneSweepSoA`, `renderPlaneSweepAoS`) in `RS_TEXTURE` mode:
  - Glass frame pixels (`22`) and white glints (`26`) stay opaque.
  - Glass pane pixels (`25`), shared interior faces between adjacent `BLOCK_GLASS` blocks, and the eye's own voxel (when inside glass in noclip) let rays pass through to whatever sits behind.
  - Crosshair targeting (`out_hit != nullptr`) and non-texture diagnostic styles (`render_style != RS_TEXTURE`) keep treating glass as solid so players can still target/mine/place against it.
- Added `sweepShadePal()` so V-Sweep and Plane Sweep reuse the already-sampled texel instead of reading the texel cache twice per hit.
- Dropped the redundant `WORLD_H_CONST` template parameter from `traceRaySpecialized` and `renderStripsSpecialized` (reading `active_world_h` directly, matching V-Sweep and Plane Sweep). This collapses 6 `ENGINE_IRAM` ray-tracer instantiations down to 2 (`nosdk8266` IROM `390,172 -> 382,452 B`, `-7,720 B`, `+0 B` IRAM / `+0 B` DRAM; also expected to reclaim ~7+ KiB of `.iram.text` on Arduino ESP8266, which was at 29 B free in V64ah).

### Generator v8 desert cacti (`types.h`, `generator.h`, `residency.h`)
- Bumped `CURRENT_GENERATOR` from `7` to `8`.
- Added `cactusAllowed()`, `cactusHeightAt()`, and `generateCacti()` for `generatorVersion >= 8`:
  - Spawns 1–3 block tall `BLOCK_CACTUS` columns on dry sand (`climate == 1`, `shoreType == 1`, `h > water_level`, `h < 28`, no cardinally adjacent terrain higher than `h`) in **Desert** (`preset 5`) and **Mixed** (`preset 8`) worlds.
  - Uses one jittered `0..2` candidate per `4×4` cell so two cacti never spawn cardinally adjacent and placement stays completely local to each `8×8` subchunk.
  - Worlds saved with `generatorVersion <= 7` keep their exact v7 output (0 cacti).
- Updated `resComputeColumnSummary()` (`residency.h`) to include `generatorVersion >= 8` cactus heights in Desert and Mixed worlds.

### WASM & Web tools (`engine/simulator.cpp`, `web/`)
- Updated `labTraceRay()` in `engine/simulator.cpp` for `traceRaySpecialized<bool>`.
- Fixed a pre-existing WASM bump-allocator exhaustion in `engine/simulator.cpp`: added `small_arena[4][4096]` so small allocations (`texel_cache`, edge buffers) do not exhaust the 2-slot big `arena` needed by Plane Sweep lanes.
- Rebuilt `web/engine.wasm` (`sh build-wasm.sh`, 267 KB).
- Updated `web/scene.js` to accept generator versions `0..8` and block IDs `0..15`, and added `<option value="8" selected>VNEXT (v8)</option>` to `web/map.html` and `web/renderlab.html`.

### Tests & Captures
- Added `tests/cpp/glass_cactus_test.cpp` (integrated into `tests/ui/run.sh`, isolated in `$T/glass_cactus` so tracked `saves/` is untouched): verifies solid crosshair targeting, cutout transparency across all 4 renderers (straight-on, oblique across adjacent glass blocks, inside glass noclip, and solid `RS_BLOCK_ID`), v7 compatibility (0 cacti), non-desert presets (0 cacti), Desert heights 1–3 on sand with spacing + valid summaries, and Mixed desert biomes.
- Updated `tests/javascript/generation_test.js` for v8 and Desert cactus presence (`materials[15] > 0`).
- Added `esp8266emu` ST7735 `128×128` captures: `docs/emulator/desert_cacti_v8.png` and `docs/emulator/desert_glass_window.png`.

## Validation
- **Source & docs written:** `firmware/minespclone/renderer.h`, `types.h`, `generator.h`, `residency.h`, `engine/simulator.cpp`, `web/engine.wasm`, `web/scene.js`, `web/map.html`, `web/renderlab.html`, `tests/cpp/glass_cactus_test.cpp`, `tests/javascript/generation_test.js`, `tests/ui/run.sh`, `docs/DEVELOPMENT.md`, `docs/emulator/desert_cacti_v8.png`, `docs/emulator/desert_glass_window.png`.
- **Host tests:** `bash tests/ui/run.sh` passed (`[GLASS-CACTUS] desert=46 (h1=6 h2=19 h3=21) mixed=39 ok`, `[RESPRED] 198 worlds, 114048 subchunks: 50726 empty, 38136 predicted (75% of empty), 0 wrong`, `texel_cache_test: ok`). `glass_cactus_test.cpp` also passed under `-fsanitize=address,undefined`.
- **WASM build & JS tests:** `sh build-wasm.sh` built `web/engine.wasm` (267 KB); `diagnostic_palette_test.js`, `chunk_inspector_test.js`, and `generation_test.js` passed against it.
- **Firmware compile:** `MAIN_MHZ=160 FLASH_MHZ=40 ./nosdk8266/build-nosdk.sh` succeeded (`IRAM 5,288 B` `+0 B`, `DRAM 10,760 B` `+0 B`, `IROM 390,172 -> 382,452 B` `-7,720 B`). Arduino ESP8266, `nonos8266`, and ESP32 compiles not run in this VM (toolchains not installed; CI covers them).
- **Emulator run:** booted `nosdk8266` 160 MHz in `esp8266emu` (ST7735 `128×128`), generated a Desert v8 world showing ribbed cacti on sand, placed two stacked glass blocks in front of the cactus, and visually verified see-through sand/horizon/cactus behind the opaque frame and glints (`3.6 FPS` in HDDA).
- **Hardware:** not run or validated on physical ESP8266/ESP32 hardware yet.
