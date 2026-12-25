# Refactor v2 — restructuring plan and agent handoff

**Status:** Phases 0 to 4 merged. Phase 6 (comments) is in review, one PR per folder. Phase 5 (globals) is not started. The layout inventory below describes the original V64am plan.
**Owner decisions:** open, see [Owner decisions](#owner-decisions). Phases 0 and 1 do not depend on them; later phases name the decision they wait on.

This file is the brief for any agent that picks up a Refactor v2 phase. Read **Ground rules**, then only the phase you were given.

---

## Ground rules for every phase

1. **One phase = one PR** (Phase 4: one PR per header, Phase 5 and 6: one PR per module or folder). Do not mix phases.
2. **Version numbers:** add one changelog fragment `docs/changes/<name>.md` (format in `docs/changes/README.md`), write the version placeholder from `docs/changes/README.md` wherever an ID must appear (this file does not spell it out, because the bump workflow would replace it here too), and leave `MINESPCLONE_VERSION`, the top of `docs/CHANGELOG.md`, the `Version` / `Last updated` lines of `docs/DEVELOPMENT.md` and `docs/version_history/` alone. Never renumber an open PR.
3. **Moves keep code order.** A move or split must keep every function and variable in the same order inside the single translation unit, with its `static`, `IRAM_ATTR` / `ENGINE_IRAM`, `PROGMEM` and `volatile` untouched. That is what lets the firmware come out byte-identical. No firmware file uses `__FILE__` or `__LINE__`, so identical output is a realistic check.
4. **IRAM is nearly full** (35 B left on the V64ay Arduino ESP8266 build, see the baseline below). No phase may add `IRAM_ATTR`, turn an inline helper into a separate IRAM function, or move a buffer between heap, static DRAM and IRAM.
5. **Run structural PRs when no other PR is open** (Phases 2, 3 and 4 touch many files). If another PR is open, ask the owner first.
6. **The post-merge workflow must still pass.** `.github/workflows/version-bump.yml` runs `tools/release_bump.py` and `tools/gen_code_map.py` after every merge and pushes to `main`. Any PR that moves a file must update the paths those scripts use in the same PR, and run `python3 tools/release_bump.py --dry-run` and `python3 tools/gen_code_map.py` locally.
7. **Report levels separately** as `AGENTS.md` asks: source written, host tests, native build, WASM build, firmware compile, runs on hardware. A pure move that passes the identical-output check still needs one board flash before anyone calls it validated on hardware.

## Baseline (make it before Phase 1)

For each firmware build, save `xtensa-*-size -A` of the ELF (IRAM, DRAM, flash per section). For the three bare-metal builds also save the SHA-256 of the flashable `.bin`:

| Build | How (see `AGENTS.md`) | Saved |
| --- | --- | --- |
| Arduino ESP8266 160 MHz | `pio run -e esp8266_160mhz -d firmware/minespclone` or arduino-cli | section sizes |
| Arduino ESP32 (core 3.x and 2.x) | PlatformIO envs in `firmware/minespclone/platformio.ini` | section sizes |
| nosdk8266 | `MAIN_MHZ=160 ./platforms/nosdk8266/build-nosdk.sh` | section sizes + `.bin` SHA-256 |
| nonos8266 | `./platforms/nonos8266/build-nonos.sh` | section sizes + `.bin` SHA-256 |
| nosdk32 | `./platforms/nosdk32/build-nosdk32.sh` | section sizes + `.bin` SHA-256 |

[The V64ay baseline](../tools/fw_baseline.json) records mapped ELF sections from the six Pages symbol archives at `0cc7a82`. Each archive and each bare-metal image was checked against that deployment’s manifest. The Arduino ESP8266 image uses 32,733 bytes across `.text` and `.text1`, leaving **35 bytes** of IRAM.

To reproduce the nosdk8266 comparison, use the Debian Xtensa packages listed in `AGENTS.md` and run from the repository root:

```bash
SOURCE_DATE_EPOCH=1797790495 MAIN_MHZ=160 FLASH_MHZ=80 IRAM_TIER=3 ./platforms/nosdk8266/build-nosdk.sh
python3 tools/fw_sizes.py
```

The timestamp matches the reference firmware's embedded build time. For byte comparisons, use the same version, compiler and build timestamp on both sides. CI reports section deltas against the 28,756-byte nosdk8266 IRAM baseline and fails only when IRAM use passes the full 32,768 bytes (since V64cj; before that it failed on any growth over the baseline). The other five targets are reference measurements for later moves.

---

## Where things stand (V64am)

| Measure | Value |
| --- | --- |
| Tracked files / lines | 902 files, about 140,000 lines |
| `firmware/minespclone/` | 62 files plus `fonts/` (20 font headers), 24,657 lines, no code subfolders |
| Five largest headers | `device_ui.h` 2,281 · `renderer.h` 2,137 · `world.h` 1,887 · `device_oled_2bit_impl.h` 1,424 · `oled_2bit_core.h` 1,231 lines |
| Version-tag comment lines (`V6xx:`) | about 1,016 in 50 firmware files (`device_ui.h` 118, `world.h` 45, `renderer.h` 33) |
| `#if` / `#ifdef` lines | 325 (ESP8266 60, ESP32 48, `MINESPCLONE_HOST_MOCK` 16, `ARDUINO` 13) |
| Non-const file-scope variable lines | about 360 (`device_ui.h` 53, `world.h` 52, `device_oled_2bit_impl.h` 49, `engine_state.h` 26) |
| `IRAM_ATTR` sites | 13 in 7 headers |
| Files outside firmware that name `firmware/minespclone` | 121 (54 in `tests/`, 16 in `tools/`, 4 workflows, ports, desktop, engine, docs) |
| TODO / FIXME | 7 |

**Include chain.** The sketch and ports now include `minespclone_app.h`. It loads the following headers in order — `device_platform.h`, `engine.h`, `device_session.h`, `device_ui.h`, `device_app.h`, `device_scheduler_diagnostics.h`. `engine.h` pulls in `types`, `noise`, `codec`, `engine_state` (→ `generator`), `world` (→ `residency`, `storage` → `region`), `renderer` (→ `render_output`), `engine_config`, `physics`. `device_ui.h` pulls in 21 UI, menu, log and OLED headers. Many headers include nothing and rely on what came before, so **the order is load-bearing**. Regenerate the full list with `python3 tools/list_includes.py`.

**Who depends on the flat path.**

- The six-header list is copied into `platforms/nosdk8266/main.cpp`, `platforms/nonos8266/main.cpp`, `platforms/nosdk32/main.cpp`, `desktop/device_host.h` and seven tests in `tests/ui` and `tests/cpp`.
- About 40 host tests include single headers as `../../firmware/minespclone/<file>.h`.
- `platforms/nosdk8266/build-nosdk.sh` / `.bat`, `platforms/nonos8266/build-nonos.sh` / `.bat` and `platforms/nosdk32/build-nosdk32.sh` pass `-I firmware/minespclone`.
- `firmware/minespclone/firmware_version.h` is read by `tools/release_bump.py`, `tests/cpp/release_bump_test.sh`, `.github/workflows/changes-check.yml`, `version-bump.yml`, `static.yml` and `tests/ui/run.sh`.
- `tests/ui/run.sh` greps `firmware/minespclone/*.h` (a flat glob) for the PROGMEM and literal-copy rules.
- `tools/gen_code_map.py` keeps one description per file path.

**What each build needs from the layout.**

| Build | Entry | Needs |
| --- | --- | --- |
| Arduino IDE / arduino-cli | `firmware/minespclone/minespclone.ino` | Sketch folder named like the `.ino`. Only the root and `src/` are documented as part of a sketch (today's `fonts/` works, so real behaviour is wider, but do not rely on it) |
| PlatformIO (CI) | `firmware/minespclone/platformio.ini`, `src_dir = .` | Any subfolder works; CI cache keys hash the `platformio.ini` path |
| nosdk8266, nonos8266, nosdk32 | `build-*.sh` + `main.cpp` | `-I firmware/minespclone`; `platforms/nosdk32/shim/FS.h` includes `../../platforms/nosdk8266/littlefs/lfs.h` |
| Simulator wasm | `scripts/build-sim.sh` → `web/sim_main.cpp` → `desktop/device_host.h` | Run from repo root; writes `web/sim.js`, `web/sim.wasm` |
| Render lab wasm | `scripts/build-wasm.sh` → `engine/simulator.cpp` | Writes `web/engine.wasm`; **Pages serves the committed copy**, no Pages job builds it |
| Host tests | `tests/ui/run.sh` (bash), one `g++` line per `tests/cpp` program | Run from repo root with `-I.` |
| Pages | `.github/workflows/static.yml` | Builds 6 firmware sets and both simulators, then uploads the **whole repo** (`path: .`) |

At V64am no workflow ran the host suites. Phase 0 adds `.github/workflows/tests.yml` for every pull request.

---

## Target layout

### Firmware

`src/` is the one subfolder the Arduino sketch rules document, so code goes there. Includes inside `src/` are written relative to the including file (`#include "../world/world.h"`), which works in arduino-cli, PlatformIO, the bare-metal scripts, emcc and the host tests without new `-I` flags.

```
firmware/minespclone/
  minespclone.ino            streaming-diagnostics #define, then #include "src/minespclone_app.h", setup()/loop()
  platformio.ini
  src/
    minespclone_app.h        the shared application include order
    core/      types, noise, codec, engine_config, engine_state, engine.h,
               firmware_version, text_copy, log_filter, flash_guard, platform_flash
    world/     generator, world (split), residency, region, storage, save_map, physics
    render/    renderer (split), render_output, display_mode
    oled/      oled_2bit_core (split), oled_2bit_i2s, esp8266_slc_i2s_regs,
               device_oled_2bit, device_oled_2bit_impl (split), device_oled_menu,
               device_oled_screens, device_oled_transport, ssd1306_clean
    ui/        device_ui (split), device_ui_tft, device_ui_oled, device_ui_keyboard_renderer,
               keyboard_layout, menu_database, menu_pages, menu_tft_descriptions, menu_console,
               about_sprites, device_font, fonts.h, fonts/, device_mem_view, device_player
    log/       device_log, device_log_convert, px1, device_px1_bench
    net/       server, device_files, route_table, net_names
    usb/       usb_host, usb_ls
    app/       device_platform, device_diagnostics, device_scheduler_diagnostics,
               device_session, device_app
```

Folder names wait on owner decision **D1**.

### Repo root

```
README.md  AGENTS.md  LICENSE  .gitignore  index.html (Pages redirect)
.github/  docs/  firmware/  desktop/  engine/  web/  tests/  tools/  examples/
platforms/  platforms/nosdk8266/  platforms/nonos8266/  platforms/nosdk32/      moved together (nosdk32 reaches into platforms/nosdk8266/littlefs)
scripts/    build-sim.*  build-wasm.*  scripts/build_sim_nosdk.sh  run-builder.*  scripts/run-webserver.bat
tools/bench/px1_bench_min.cpp                     today's root bench.cpp
```

---

## Phases

### Phase 0 — Safety net (no code moves)

- **Goal:** every later PR is checked by the host tests and a firmware size comparison.
- **Steps:**
  - Add `.github/workflows/tests.yml` on `pull_request`: `bash tests/ui/run.sh`, every `tests/cpp` program (copy the `g++` lines from `run.sh` and the test headers), `node` over `tests/javascript/*.js`, `python3 tools/release_bump.py --dry-run`, `python3 tools/gen_code_map.py` (then `git diff --exit-code docs/MAP.md` is **not** required, since MAP is regenerated on merge).
  - Add the nosdk8266 build to that workflow and a `tools/fw_sizes.py` that compares `xtensa-lx106-elf-size -A` with a committed baseline and fails on any IRAM growth. Post the table as a job summary.
  - Fix `AGENTS.md`, which says `sh tests/ui/run.sh`; the script uses `pipefail` and needs `bash`.
- **Check:** the workflow is green on this PR, and red on a throwaway branch that changes one line of `tests/ui/golden/menu_snapshot.txt`.

### Phase 1 — One entry header

- **Goal:** the include order lives in one file, so moving headers later touches one list.
- **Steps:**
  - Create `firmware/minespclone/minespclone_app.h` holding today's six includes in order. It moves to `src/` in Phase 3.
  - `minespclone.ino`, `platforms/nosdk8266/main.cpp`, `platforms/nonos8266/main.cpp`, `platforms/nosdk32/main.cpp`, `desktop/device_host.h` and the tests that include the six-header list include it instead. The streaming-diagnostics `#define` that must sit above the includes stays where it is, before the new include.
  - Add `tools/paths.py` (`FIRMWARE_DIR`, `VERSION_H`) and use it in `release_bump.py`, `gen_code_map.py`, `list_includes.py`, `list_functions.py`. In the workflows and `run.sh`, read the version header path from one variable at the top.
- **Check:** all firmware builds match the baseline section sizes and bare-metal hashes; host tests green; `release_bump.py --dry-run` works.

### Phase 2 — Repo root and committed output

- **Waits on:** D2 (assets), D3 (desktop `.exe`). The script and port moves can go first.
- **Steps:**
  - Move root build/run scripts into `scripts/`, the three ports into `platforms/` (together), `bench.cpp` into `tools/bench/`. Update `static.yml`, `build-wasm.yaml`, `tools/builder_server.py`, the READMEs, `AGENTS.md`, `docs/ESP8266_TARGETS_AND_TOOLING.md`.
  - Add a render-lab job to `static.yml` that runs `scripts/build-wasm.sh` and hands `web/engine.wasm` to the deploy job, as the simulator jobs already do.
  - Then remove committed output and gitignore it: `web/engine.wasm`, `web/sim.wasm`, `web/sim.js`, `desktop/*.exe`, `tools/device_ui_canvas_preview.exe`, `saves/`, `desktop/saves/`, `desktop/device_data/`, `archives/`, `tests/results/`.
  - Change the Pages deploy to upload a staged folder (`web/`, `docs/`, `index.html`, `web/prebuilt/`) instead of `path: .`.
- **Check:** a test deploy loads Home, Simulator, Render Lab, Map, Flasher and Docs; firmware hashes unchanged.

| Item | Size | Used by | Plan |
| --- | --- | --- | --- |
| `desktop/*.exe` (3), `tools/device_ui_canvas_preview.exe` | about 1.5 MB | Windows users of the desktop builds | Remove; see D3 |
| `web/sim.wasm`, `web/sim.js` | about 0.7 MB | Simulator; Pages already builds them | Remove once the staged Pages folder takes the built copy |
| `web/engine.wasm` | about 0.3 MB | Render lab, map, chunk inspector | Build it in `static.yml` first, then remove |
| `saves/`, `desktop/saves/`, `desktop/device_data/` | small | Written by host tests and the desktop build | Remove and gitignore |
| `archives/verification/` (V60f–V60j, 64 files) | 152 KB | Nothing | Remove, or move beside the V60 notes |
| `tests/results/*.txt` | 104 KB | Old result dumps | Remove |
| `assets/` (19 images) | 8.1 MB | Nothing in the repo links to them | See D2 |
| `docs/version_history/` (374 notes) | 1.7 MB | Doc navigator, release bump | Keep |

**History:** removing files from the tree does not shrink clones (past commits keep them, about 12 MB packed). Rewriting history needs `git filter-repo` and a force push of `main`, which breaks clones, forks, open PRs and the version-bump commits. Do not rewrite history unless the owner decides so (D4).

### Phase 3 — Firmware folders

- **Waits on:** D1 (folder names).
- **Steps:**
  - Commit 1: `git mv` the 62 files and `fonts/` into `firmware/minespclone/src/<area>/`, no content change.
  - Commit 2: rewrite only `#include` lines (relative inside `src/`), `minespclone_app.h`, the single-header test includes, the `-I` flags in the port scripts, the grep globs in `tests/ui/run.sh` (`firmware/minespclone/src/**/*.h` with `shopt -s globstar`, or `grep -r`), `tools/paths.py` and the per-file descriptions in `tools/gen_code_map.py`.
  - Update `AGENTS.md` (Layout, Menu changes, OLED changes, keyboard paths) and the file list in `docs/MAP.md` header text.
- **Check:** add the `pure-move` label to the PR, so the `nosdk8266 IRAM` job fails unless every loadable section matches the base build (`tools/fw_compare.py`); host tests and both wasm builds green; `git log --follow` works on a moved file.

### Phase 4 — Split the five largest headers

One PR per header, in this order: `renderer.h`, `world.h`, `oled_2bit_core.h`, `device_oled_2bit_impl.h`, `device_ui.h`. Cut along the function groups in `docs/MAP.md`; the old header stays and includes the new pieces in order. Line numbers are from V64am and only show the seams; use `docs/MAP.md` for the current ones.

| Header (lines) | New pieces | Seams (V64am lines) |
| --- | --- | --- |
| `renderer.h` (2,137) | `atlas.h` textures + texel cache · `sky.h` sky and clouds · `hdda.h` HDDA tracer and strips · `vertical_sweep.h` · `plane_sweep.h` SoA + AoS · `renderer.h` keeps `engineRenderViewport` | 18–216 · 217–460 · 461–919 · 920–1351 · 1352–2067 · 2068–end |
| `world.h` (1,887) | `pool.h` pool, eviction diagnostics, voxel access · `world_console.h` chunk-fail and console commands · `voxels.h` get/set, residency queries, unload · `gen_jobs.h` · `streaming.h` load, evict, stream order · `pool_lifecycle.h` reset, regrow, spawn preload | 53–362 · 363–593 · 594–836 · 837–953 · 954–1590 · 1591–end |
| `oled_2bit_core.h` (1,231) | `phase_encoder.h` I2C phases for the SPI FIFO · `plane_stream.h` planes, prefetch, demo, HUD · `grey_settings.h` transports, mux, plane time, clamp · `grey_rows.h` settings rows and text | 41–266 · 267–518 · 519–979 · 980–end |
| `device_oled_2bit_impl.h` (1,424) | `grey_spi.h` SPI and Timer1 async · `grey_i2s.h` I2S and SLC DMA · `grey_session.h` streams, start/stop, present, settings · `grey_demo.h` probe, gameplay body, demo and lab | 48–362 · 363–589 · 590–1080 · 1081–end |
| `device_ui.h` (2,281) | `menu_model.h` items, page/state maps, descriptions, build items · `menu_settings.h` the `MenuSetting` table and toggles · `log_viewer.h` saved-log viewer and log options · `wifi_manager.h` scan, password, keyboard · `menu_input.h` actions, serial remote, `updateMenuInput` · memory diag joins `device_mem_view.h` · `device_ui.h` keeps splash, `renderMenuScreen`, `renderFrame` | 35–105, 462–718, 1348–1499 · 719–1347 · 183–461 · 1500–1788 · 1825–2272 · 106–182 |

- **Check (first four):** `pure-move` label (identical firmware against the base build, see Phase 3); host tests green; for the OLED headers also `sh tools/oled_screens_preview.sh` and `sh tools/oled_gameplay_check.sh` pictures unchanged.
- **`device_ui.h` is different:** its groups are interleaved, so the split reorders code. Its check is unchanged `tests/ui` goldens, section sizes within a few bytes and one board boot. Its last split (V63cs) followed the owner's plan, so agree the cut points first (D6). Follow the **Menu changes** rule in `AGENTS.md`.
- **`device_ui.h` as split (D6 decided 2026-12-24):** the order of the old code forced these adjustments to the table above. `menu_model.h` holds the state, the pinned-status helpers, the page maps and descriptions, and includes the log headers in its middle because they need its state and its descriptions need them. `menuSettingFor` and `menuBuildItems` are in `menu_settings.h` (they read its table). `menuLogSelectionHint`, `menuTitleForState` and `menuRenderDiagFinish` stay in `device_ui.h` (they need the settings state, and the screens use them). Of the memory block only the heap tracker (`memDiagTrack` ... `memDiagTick`, `menuOpenMemDiag`) moved to the top of `device_mem_view.h`; the page flags stay in `menu_model.h` because settings and the OLED code read them earlier. `wifi_manager.h` holds the Wi-Fi state and logic, `menu_input.h` the page changes and input.

### Phase 5 — Globals and ownership

- **Goal:** each module's loose file-scope variables live in one struct, so ownership is visible.
- **Steps (one PR per module, smallest first: `usb`, `net`, `log`, then `render`, `world`, `oled`, `ui`):**
  - Group the module's variables into one state struct with one `static` instance, for example `static WorldState g_world;`, and change uses to `g_world.field`.
  - `engine_state.h` keeps only what several modules share (config, seed, renderer mode, bench requests), with a comment naming the owner of each field.
  - `volatile` request flags set from ISRs or the web server stay `volatile`.
  - Large buffers keep their storage class and placement.
  - No classes, no new indirection in hot render paths.
- **Progress (2026-12-25):** `usb` (PR 202), `net` and `log` (PR 204) merged; `render` config (`g_display`, `g_output`) and `ui` (`g_wifi_ui`, `g_menu`) follow. Left ungrouped on purpose, because they are read per pixel or per ray and IRAM headroom is 35 B: the texel cache (`atlas.h`), sky and clouds (`sky.h`), plane and hsweep tables and carries, `render_row_lo/hi`, `strip_buf`, and the edge/`fs_err` buffers. Group them only with a measured no-cost result. `oled` part 1 groups only the cold demo state (`g_demo` in `grey_demo.h`: SPI probe, tuning demo, game demos). Left alone on purpose: the I2S and SPI transport state (`grey_i2s.h`, `grey_spi.h`, `phase_encoder.h`: DMA/ISR flags, `volatile` async markers, buffers, cycle counters), the I2C park state and HUD bookkeeping in `grey_session.h`, and the generic names in `device_oled_2bit.h` (`gameplay`, `menu_page`), which are too common to rename safely by script. `core` and `app` part 1 group the benchmark state (`g_bench`, `core/engine_state.h`) and the shared Wi-Fi candidate state (`g_wifi_session`, `app/device_session.h`). Left alone: `cfg`, `renderer_mode`, `worldSeed` and the other engine-wide values read by every module and the renderers, the `volatile` request flags (`requested_renderer`, `camera_command`, `menu_sync_req`), the crash-diagnostics stage and storage records (`device_diagnostics.h`, written from fault paths), the platform objects (`lcd`, `oled`) and the `g_io_*` counters. `world` part 1 groups only the save and diagnostics state: `g_save` (`storage.h`: save backoff, flash-full mode, save-screen text and progress, the volatile compaction-cancel flag), `g_pool_diag` (`pool.h`: load/eviction counters) and `g_world_retry` (`world_console.h`: failed-chunk retry cursor and timers). Left alone: the pool bitmaps and slot tables, `world_cols`/`world_fail`/`world_cone` and the window pointers, stream offsets, residency tables and flags (`residency.h`), the region cache, the stall arrays, the gen-job queue and epoch, `volatile` flags, and the flash-tier `g_fm`/`g_ft` (already structs, only built with `MINESPCLONE_FLASH_CACHE`). Those are read per chunk or per ray, or their declarations are interleaved with the functions that use them. In `log`, defaults that depended on later constants are literals guarded by a `static_assert`.
- **Check:** IRAM and DRAM totals within ±16 B of the previous build; host tests green; one emulator boot to gameplay with the script in `AGENTS.md`; one board flash every two PRs.

### Phase 6 — Version-tag comments

- **Waits on:** nothing (D5 decided 2026-12-24). Do it after Phase 4 so the splits do not carry the churn.
- **Rules (suggested):**
  - Keep the reason, drop the tag: `// V63dt: allocated when…` becomes `// Allocated when…`. `git blame` and `docs/version_history/` keep the when.
  - Keep the tag where the comment points to a hardware failure (Exception 3/9, boot loop, IRAM overflow): `// Hardware fault V63aq: …`, and list these in a new `docs/HARDWARE_LESSONS.md`.
  - Delete comments that only say what changed ("was 384 B", "moved here in V63cs").
  - Add to `AGENTS.md`: new comments explain why, not when; the changelog fragment holds the when. The version placeholder stays for `?v=` queries and the version string.
  - Use a script to list every tagged comment per file; review by hand, one folder per PR.
- **Check:** comment-only diff (no code lines in `git diff -w`), identical hashes, `tests/ui/run.sh` grep checks still pass.

---

## Risks

- **IRAM** (about 700 B left): the Phase 0 size check fails a PR on any IRAM growth.
- **Post-merge workflow:** a PR that moves files without updating `tools/gen_code_map.py` / `release_bump.py` paths breaks the version-bump push. Phase 0 runs both in CI.
- **Open PRs:** Phases 2–4 conflict with any open PR. Run them when nothing else is open.
- **Host-only passes:** host tests define `PROGMEM` as nothing (see the PROGMEM rules in `AGENTS.md`). Phases that touch flash tables or ISR-shared state still need a board run.
- **Arduino sketch rules:** code under `src/` avoids relying on undocumented subfolder behaviour.
- **Version placeholder in docs:** the bump workflow replaces the placeholder everywhere except a short skip list in `tools/release_bump.py`. A doc that spells it out literally gets the new ID written into it on merge.
- **Pages path change:** a staged Pages folder stops publishing `tools/`, `tests/` and `assets/`; outside links to those break.

## Owner decisions

Each is open until the owner answers; the suggestion is only a default.

| ID | Decision | Suggestion | Blocks |
| --- | --- | --- | --- |
| D1 | Folder names under `src/` | `core`, `world`, `render`, `oled`, `ui`, `log`, `net`, `usb`, `app` | Phase 3 |
| D2 | `assets/` (8.1 MB, unreferenced): delete, or keep chosen images in `docs/images/` | Keep all owner photos in `assets/` | Resolved |
| D3 | Where Windows users get desktop `.exe` files | GitHub Actions artifact | Resolved |
| D4 | Rewrite git history to shrink clones | No | — |
| D5 | Version-tag comments: keep reason and drop tag / drop entirely / leave | Keep reason, drop tag, keep hardware-fault tags. **Decided 2026-12-24 ("Phase 6, comments")** | Resolved |
| D6 | `device_ui.h` cut points | Table in Phase 4. **Decided 2026-12-24 ("Yes, use the plan's cuts")**; the code order forced three adjustments, listed in the Phase 4 table notes | Resolved |
| D7 | Which session or agent does each phase | — | — |

## Progress

| Phase | State | PR |
| --- | --- | --- |
| 0 Safety net | Merged in V64az. | [#75](https://github.com/kouzerumatsukite/Minespclone/pull/75) |
| 1 One entry header | Merged in V64ba. Desktop keeps its own loop driver. | [#76](https://github.com/kouzerumatsukite/Minespclone/pull/76) |
| 2 Repo root and committed output | Merged in V64bi. Assets kept as owner photos. Windows executables come from the `minespclone-desktop-windows` Actions artifact. | [#87](https://github.com/kouzerumatsukite/Minespclone/pull/87) |
| 3 Firmware folders | Merged in V64em (#188): pure move, nosdk8266 sections identical to the base build. `surface_pool.h` is in `world/`; `view_distance.h` and `iram_tiers.h` in `core/`; `iram_tier*.ld` stay in `firmware/minespclone/`. | this PR |
| 4 Header splits | Complete (PRs 189 to 193). Merged (pure moves, nosdk8266 identical): `oled_2bit_core.h` (#189), `device_oled_2bit_impl.h` (#190), `renderer.h` (#191). `world.h` split into six parts (#192). `device_ui.h` split into five parts plus the heap tracker moving to `device_mem_view.h` (this PR, cut points as decided in D6; goldens unchanged, nosdk8266 sections equal except `.bss` +8 B). Not flashed yet: needs one board boot. | #189, #190, #191, #192, this PR (`device_ui.h`) |
| 5 Globals | not started | |
| 6 Version-tag comments | In review: one PR per folder (`oled`, `world`, `render`, `core`, `ui`, `app`+`log`+`net`+`usb`), all comment-only. Kept hardware-fault tags are in [HARDWARE_LESSONS.md](HARDWARE_LESSONS.md); `tools/list_version_comments.py` lists what is left. | #194, #196, #197, #198, #199, this PR |

Update this table in each phase's PR.
