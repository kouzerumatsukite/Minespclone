# ESP Voxel Engine / Minespclone — Project Roadmap & Development Context

**Project:** ESP Voxel Engine / Minespclone  
**Architecture:** Shared voxel-engine concepts with ESP firmware, native desktop, and browser/WASM environments.  
**Roadmap structure:** Parallel development tracks, with independent version numbering and integration points.

---

# 1. Project Vision

Minespclone is a voxel engine and world simulator designed to operate across multiple environments:

- ESP8266 / ESP32 firmware.
- Native desktop application using SDL2.
- Browser-based simulator using WebAssembly.
- Display interfaces including TFT and SSD1306 OLED.
- Development and inspection tools for world data, storage, diagnostics, and scene interchange.

The long-term objective is not merely to make the engine run on different platforms. It is to establish a shared engine ecosystem in which world data, simulation, rendering, persistence, and inspection tools can work together.

Development is intentionally parallel. Firmware, desktop, browser, interface, and tooling work may progress independently before being integrated.

# 2. Versioning and Development Tracks

There are three principal version families:

| Prefix | Track | Purpose |
|---|---|---|
| V | Firmware / engine | ESP engine, storage, streaming, hardware interfaces |
| D | Desktop | Native engine integration and SDL2 application |
| W | Web / WASM | Browser engine and simulator |

Additional cross-cutting work includes display interfaces, console tools, diagnostics, and filesystem management.

These tracks are not required to advance at the same pace.

A milestone being implemented in one environment does not automatically mean it is validated in another.

# 3. Historical V-Series Roadmap

## V59 — Terrain Generation

**Status: Historical completed milestone**

Terrain generation and related engine work formed the foundation for subsequent architectural changes.

V59h was previously declared complete.

## V60 — Architecture Refactoring and Decoupling

**Status: Completed / merged**

Main purpose:
- Refactor source architecture.
- Decouple engine components.
- Establish a more maintainable foundation for multiple execution environments.
- Preserve compatibility with generated voxels, compressed streams, rendered pixels, and existing storage.

V60 was the architectural transition leading into the subsequent infrastructure and streaming work.

## V61 — Infrastructure, Diagnostics, Renderer Inspection, and Hardware Support

**Status: Completed baseline work, with SSD1306 support established as an important prerequisite**

Areas of work:
- Infrastructure and platform support.
- Diagnostics and renderer inspection.
- Hardware integration.
- Display and menu interfaces.
- SSD1306 support.

### SSD1306 requirements

Target display: 128×64 monochrome OLED.

Preserved layout:
- Rows 0–15: HUD/title region.
- Separator at row 15.
- Lower 48 rows: Menu 1, Menu 2, separator, Info row 1, Info row 2.
- During menu navigation, the HUD displays the current page title.

Preserved defaults:
- CS = GPIO 4.
- DC = GPIO 5.
- `MINESPCLONE_OLED_MENU_PREVIEW = 0`.
- `MINESPCLONE_SSD1306_MENU = 0`.
- `MINESPCLONE_SSD1306_MENU_ONLY = 0`.

Do not change these defaults without an explicit newer user requirement.

Superseded in V63bs at the owner's request (2026-12-09, "make display adaptable without having to reflash"): `MINESPCLONE_SSD1306_MENU` now defaults to 1 and the display is detected at boot (`MINESPCLONE_DISPLAY = 0`, auto); CS/DC pins unchanged. See `docs/version_history/V63bs_Display_Autodetect.md`.

## V62 — Sparse Chunk Residency

**Status: Historical roadmap milestone; implementation status should be checked against the current source before declaring every requirement complete.**

What the source shows (checked 2026-12-12 for the V64 plan, not a requirement-by-requirement audit): `types.h` has the four residency states per subchunk (UNLOADED, LOADING, RESIDENT_EMPTY, RESIDENT_DATA) packed into one byte per column; `world.h` keeps occupied subchunks in a fixed slab pool (344 B per slot, one allocation) and known-empty ones without a slot, in a toroidal ring window of columns. V64 (section 8) builds on this.

Purpose:
- Introduce sparse chunk/subchunk residency.
- Avoid requiring the entire world to remain resident in memory.
- Establish a foundation for scalable world streaming.

SSD1306 support was explicitly treated as a prerequisite before advancing to V62.

## V63 — Streaming and Persistence

**Status: Active development line; main is at V63gs (2026-12-12 23:26 WITA). The live state of every V63 version is in [DEVELOPMENT.md](DEVELOPMENT.md); this section keeps only the milestones that shaped the plan.**

Core responsibilities:
- Cooperative chunk loading and generation.
- Dirty tracking.
- Persistent world storage.
- Safe eviction and restoration.
- Storage diagnostics and pool management.
- Player-aware streaming and spawn safety.
- Browser/firmware integration.

Earlier V63 work included:
- Chunk residency and persistence.
- Eviction and restoration.
- Player commands.
- WASM and console integration.
- Free-fly controls.
- Touch controls.

### V63n — Last archive baseline

**Status: Historical. The last full-project ZIP baseline; since then the GitHub repository (`kouzerumatsukite/Minespclone`, branch `main`) is the source of truth, and versions land there as merged pull requests.**

Features consolidated into this baseline included:
- TFT preview and interface work.
- Text word-wrapping improvements.
- OLED marquee work.
- Previous firmware and engine changes.

The V63n baseline superseded the earlier V63j snapshot as the source of truth.

Last known full baseline archive:
`Minespclone-V63n-MERGED-TFT-Word-Wrapping-OLED-Marquee(2).zip`

A separate roadmap update archive was also produced:
`Minespclone-V63n-MERGED-TFT-Word-Wrapping-OLED-Marquee-roadmap-updated.zip`

The roadmap update consolidated independent Desktop and WASM development tracks into the main changelog.

### V63o — Streaming Failure Handling

**Status: Compiled for the ESP8266 and running in every flashed build since the V63o–q merge (worlds load and stream); the retry lane has not been seen working on hardware yet. ESP32 compile pending.**
**Timestamp:** 2026-12-07 21:10 WITA (UTC+08:00; patch ZIP build time)

Purpose:
Fix failure handling in chunk streaming.

Previously identified problem:
- A stored record could pass checksum validation but fail during decoding.
- The scheduler treated every failed load like pool exhaustion.
- This caused unnecessary eviction attempts and repeated retries.
- Healthy chunks could be starved by one failing nearby chunk.

Implemented design:
- Introduce explicit load results:
  - `OK`
  - `BUSY`
  - `POOL_FULL`
  - `STORAGE_ERROR`
  - `DECODE_ERROR`
  - `GEN_FAILED`
- Only `POOL_FULL` triggers eviction fallback.
- Distinguish I/O errors from decode errors.
- Add retry/backoff bookkeeping.
- Avoid repeatedly saving failed eviction victims.
- Remove heap-low eviction as a supposed way to recover memory from a fixed-size pool.

Claude reported native regression tests under ASan/UBSan passing.

### V63p — Streaming Scale and Diagnostics

**Status: Merged, compiled for the ESP8266 and running in the flashed builds; its diagnostics (`MINESPCLONE_STREAM_STATS`) and failure recovery have not been seen on hardware, so it is not hardware-validated**
**Timestamp:** 2026-12-07 22:29 WITA (UTC+08:00; patch ZIP build time)

Purpose:
Improve scheduler behavior under large numbers of failing chunks and add diagnostics.

Main changes:
- Replace the previous failure table with compact per-ring-column failure bitfields.
- Track failed subchunks and failed eviction-save victims.
- Exclude failed chunks from normal nearest-first loading.
- Introduce a separate round-robin retry lane.
- Apply exponential retry intervals.
- Cap retry work at two steps per normal four-step streaming tick.
- Preserve corrupted records until intentional save.
- Add stream diagnostics behind `MINESPCLONE_STREAM_STATS`.
- Sample free heap during LittleFS file operations and report observed post-operation heap changes.
- Add an ESP8266 stack probe where supported.

Claude reported:
- Healthy chunks recover despite large groups of failing chunks.
- Mass recovery of 32 and 64 failed chunks succeeds under native stress tests.
- Ring shifts preserve failure bookkeeping.
- Corrupt records remain unchanged until intentional save.
- Native stress tests and other regression suites pass.
- No new compiler warnings compared with baseline.

Important measurement limitation:
The heap probe measures free heap at sampling points. It does not guarantee measurement of peak transient allocations that occur and are freed inside a filesystem operation.

Current validation status:
- Source and documentation inspected.
- Retry cap verified in source.
- I/O heap sampling verified in source.
- Native tests reported passing by Claude.
- ESP8266 compilation: done (V63o–q merge; DEVELOPMENT.md §2, §3).
- Runs on hardware: yes, as part of every flashed build since; the stats lines and the retry lane have not been seen in a capture.
- ESP32 compilation: pending (ESP32 track E0).
- Physical heap and stack measurements: pending.
- Actual LittleFS behavior and hardware stress: pending.

Do not describe V63p as hardware-validated.

## ESP32 track (Lolin32) — added 2026-12-12

The classic ESP32 (the owner's Lolin32: two cores, ~320 KB DRAM) gets the ESP8266's grey-mode tricks and uses its second core. Its hardware I2C did not go faster for the owner, so the SSD1306 grey modes use dual SPI there as well.

Milestones (status lives in DEVELOPMENT.md §7, "ESP32"):
- **E0 — First build and boot.** The ESP32 build has not been compiled in the V63 series; fix the build, check display detection, menus, worlds, saves.
- **E1 — Grey SPI by DMA (V63fm).** VSPI dual output, whole-plane DMA chunks, async task; validate with logic-analyzer captures (`tools/analyzer_decode.py`) and find the panel's clock limit.
- **E2 — Terrain generation on core 0 (V63fn).** Generation jobs: the streaming tick queues, a core-0 task generates, the render core commits. Pure CPU work only; flash access stays on the render core.
- **E3 — Per-core timing.** Measure render, worker and Wi-Fi time per frame before moving more work.
- **E4 — More streaming work on core 0.** Record decoding, pyramid rebuilds, save encoding, with the same job/commit pattern.
- **E5 — Bigger worlds.** More pool slots, a wider window and view distance on the ESP32's RAM.
- **E6 — Rendering on both cores.** Split the column renderer if E3 shows room on core 0.
- **E7 — SPI Probe port** (spi_master version of the ESP8266 register probe).
- **E8 — Other ESP32s.** S3 shares the dual-core work (PSRAM for a bigger pool); C3 is single core: grey SPI only.

State on 2026-12-12 (V63gs): nothing of the ESP32 build has been compiled yet. E1 has a host syntax check only, E2 has host tests (`gen_jobs_test`, with a real second thread), E3–E8 are plans. E0 waits on the owner's Lolin32.

V64 (section 8) applies to the ESP32 as well: its load order and eviction must also work with E2's queued generation (`LOAD_QUEUED`), and E5's bigger pool is where its gains will be easiest to see.

Rules carried over from the ESP8266 work: the 7-byte block framing and STOP-after-ACK-release apply to every SPI grey transport; anything the worker core produces is committed by the render core; the ESP8266 keeps its single-core paths unchanged.

# 4. Parallel Desktop Development — D-Series

The desktop track is an independent migration and integration effort.

## D0 — Native Engine Adapter

**Status: Verified**

Native engine adapter established.

## D1 — SDL2 Presentation

**Status: Mostly verified**

SDL2 presentation integration is in place.

## D2 — Input Integration

**Status: Partial**

Remaining validation includes:
- Mining and placement behavior.
- Escape handling.
- Device UI transition behavior.

## D3 — Runtime Integration

**Status: Partial**

Runtime integration is underway but should not be treated as complete.

## D4 — Persistence Integration

**Status: Planned**

Integrate persistent world behavior with the native desktop environment.

## D5 — Desktop UI

**Status: Planned**

Develop the desktop-specific UI and related interaction workflows.

## Device simulator (V63gn, V63gr) — outside the D numbering

**Status: Source; host tests pass; the native SDL2 build compiles and runs on Linux (V63gr, dummy video driver for 5 s); not yet tried interactively or on Windows**

`desktop/device_host.h` runs the whole firmware UI (splash, menus, settings, Memory view, logs, saves, gameplay, grey OLED mixed by plane contrast) on a PC; `desktop/device_sdl.cpp` is its SDL2 window. It is separate from the render-only SDL2 frontend that D0–D3 describe, and it has not been given a D number; it may cover part of D4 (persistence) and D5 (desktop UI) once validated, which the owner decides.

Important:
Desktop milestones must distinguish native compilation, automated tests, and actual interactive application validation.

# 5. Parallel Browser / WASM Development — W-Series

The browser track is independent from the firmware and desktop release numbers.

## W0 — Build Recovery

**Status: Build recovery documented and tests passed**

Restore and validate the browser/WASM build pipeline.

## W1 — Gameplay Controls

**Status: Implemented; manual browser validation pending**

Gameplay controls have been implemented and tested through WASM builds and JavaScript tests.

Actual browser interaction still requires manual validation.

## W2–W5

**Status: Undocumented**

Do not invent milestones or retroactively assign existing work to these stages.

Further browser roadmap milestones must be documented before assigning their numbers.

Open question for the owner: `docs/version_history/W2_SHARED_CONSOLE.md` (2026-12-05) describes the shared command console as "W2", and the changelog's timeline table lists "W2 shared console", while the changelog's track summary says that work is not labeled W2. Until the owner settles it, W2 stays undocumented here.

## Browser device simulator (V63gn) — outside the W numbering

**Status: Source; `web/sim_main.cpp` compile-checked with g++ and clang; the WASM build (`build-sim.sh`, Emscripten) has not been run, so `web/simulator.html` has not been tried in a browser**

`web/simulator.html` is now the device simulator (the same firmware UI as the desktop one, worlds kept in IndexedDB); the former render simulator is `web/renderlab.html`. The W0/W1 builds (`build-wasm.sh`, render lab) are unchanged.

# 6. Cross-Cutting Display and Interface Development

These features interact with multiple execution environments.

## TFT / Device UI

Historical work includes:
- TFT preview.
- Device UI and menu improvements.
- Keyboard layout and navigation.
- Text rendering and word wrapping.
- Font rasterization.
- Display-specific interaction.

## SSD1306 OLED

Preserve the 128×64 layout and configuration defaults specified under V61 (as superseded in V63bs).

Since V61 (details in DEVELOPMENT.md and the changelog):
- The display is detected at boot (V63bs–V63bt, V63cq): OLED only on D7/D6 (grey capable) or D2/D1, OLED + TFT on D4/D6, otherwise TFT.
- OLED-only gameplay runs on a real SSD1306 (median ~15 fps after the V63ax–V63bc speed work, from hardware captures).
- Grey (multi-bit) OLED is in the firmware since V63dz: see section 11b.

## Input devices

- Wi-Fi keyboard on TFT and OLED: validated on the TFT (V63bv–V63cd, 2026-12-10).
- Web controller and remote console over WebSocket.
- USB keyboard / mouse host (V63gm): bit-banged low-speed USB on D8 (D+) / D3 (D-), Others > Experimental, off by default. Host tests only; not yet run on the board.

## Simulator and Remote Console

Historical UI work includes:
- Console interface shared by simulator and remote control.
- Show-console toggle.
- Console width splitter.
- Automatic scrolling.
- Timestamp and autoscroll controls.
- Clear button.
- Full-height console layout where space permits.
- Limited log-history rendering.
- Scrollbar for copying.
- Touch controls for gameplay.

Console and interface work may benefit Desktop and Browser environments independently.

# 7. V63q — Filesystem Browser and Workbench

**Status: Stage 1 verified on hardware (V63r: browse, properties, hex, download, ZIP). Stage 2 written and host-tested (V63bm, V63bo); its firmware compile and hardware run are pending. Stages 3–4 planned.**
**Timestamp:** 2026-12-07 23:34 WITA (UTC+08:00; patch ZIP build time of Stage 1)

V63q is a supporting-tools development branch.

It is not a replacement for V63p and must remain independently reviewable.

The original goal is to create a filesystem manager within the device interface, allowing inspection and management of actual world files.

Planned functionality includes:
- Explore files and directories.
- Format LittleFS.
- Move files.
- Copy files.
- Rename files.
- View properties.
- Inspect binary contents.
- ZIP and unzip.
- Import and export worlds.
- Import scenes for map inspection.
- Reuse existing `map.js` formats and scene handling.

## Stage 1 — Read-Only Filesystem Browser

**Status: Compiled for the ESP8266; browse, properties, hex view, download and ZIP export verified on hardware (V63r, after the route-order fix). The R55 / `meta.bin` inspectors and the map-JSON export on a large world have not been checked on hardware.**

Current functionality:
- Browse filesystem directories.
- Inspect file properties.
- View hexadecimal/binary contents.
- Inspect `.r55` record checksums.
- Inspect `meta.bin` metadata.
- Download individual files.
- Export selected files or folders as ZIP.
- Export world folders as simulator-compatible map JSON.

The page is served at:

`http://<ESP-IP>/files`

Design decision:
The initial stage is read-only while the engine may be running and saving.

This avoids concurrent filesystem modification while the engine is using the same storage.

## Stage 1 export integrity requirement

An export must either include every requested file or fail explicitly.

Silent truncation is unacceptable.

The original display/export listing limit was approximately 600 entries. This was found to cause silent incomplete exports.

The subsequent fix separates:
- Display listing limit.
- Complete export listing.

Exports follow paginated listings and fail if a listing stalls or exceeds the per-directory hard limit of 4,000 entries.

The display is intended to show no more than 600 entries and clearly indicate that the display is capped.

A boundary issue with exactly 608 entries was found in review and is fixed: the cap is applied immediately after each page is collected, before checking whether pagination has ended. Regression tests cover directory sizes 0 to 1000, including 600, 601, 607, 608, 609 and 640, and uncapped walks at 0, 1, 608, 609, 700 and 3999.

Other review items:
- Verify compacted/indexed R55 snapshots, not only dirty overlays.
- ✅ `Dir` and `File` APIs against the installed ESP8266 Arduino core (compiled and browsed on hardware, V63r).
- ✅ File downloads through the real ESPAsyncWebServer (V63r). Chunked PX1 downloads and uploads (Stage 2) are still untested there.
- Measure memory consumption for large downloads and exports.
- Avoid duplicate paths when selecting both a directory and one of its children.
- Validate large-world exports in a real browser.

Host/mock tests are not equivalent to ESP firmware compilation or hardware validation.

## Later Filesystem Workbench Stages

Numbering follows DEVELOPMENT.md §7 ("/files workbench").

- **Stage 2 — file operations and compressed transfers (V63bm, V63bo): written, host-tested.** Rename, copy, move, delete and new folder, queued to the main loop and refused while a world runs; PX1-compressed download and upload; text view with live follow of the session log; small files of a folder bundled into one request for exports. Firmware compile and the hardware walk-through (DEVELOPMENT.md §5) pending.
- **Stage 3 — planned.** Format with a typed confirmation, ZIP / JSON world import with validation, backup and restore. Overlaps V67 (world import/export).
- **Stage 4 — ideas.** Scene import into map.js, integrity scan, folder diff, slot clone, a "damage test" action.

Stages 3 and 4 should receive explicit scope and validation criteria before implementation.

# 8. V64 — Spatially Aware Chunk Residency (next plan) and the proposed V65–V72

## V64 — Spatially Aware Chunk Residency

**Status: 📝 Plan, written 2026-12-13 (V63gt, docs only), revised the same night with the owner's ray-driven demand rule (V63gu, docs only). Owner's decision (2026-12-12): V64 is the next line after the roadmap update. No V64 code exists yet.**

V63 gives reliable chunk residency and persistence. V64 makes residency respond to what the engine actually needs to see and interact with: the renderer becomes a source of demand, not only a consumer of loaded world data.

The original proposal (visibility-aware priorities, hierarchical traversal and skipping, demand-driven loading, renderer/world coordination, smarter residency) is kept; below it is turned into milestones R0–R7 that fit the current code and the ESP8266's RAM. Release versions continue as V64a, V64b, ... in the order milestones are delivered; R-numbers name the milestones, not releases (like E0–E8 for the ESP32).

### Where residency stands at V63gs (read from the source)

- **Window:** a toroidal ring of `cols_xz × cols_xz` columns (default 5, ESP8266 maximum 6), each 8×8 blocks and 4 subchunks of 8³ tall (32 blocks). 100 subchunks at 5×5, 144 at 6×6. The ring shifts one column row when the player comes within 8 blocks of an edge (`physics.h` → `shiftWorldRing`); the outgoing row is saved (if dirty) and unloaded synchronously.
- **Pool:** one `malloc` of `SubChunk` slabs, 344 B each (256 B of 4-bit voxels + 88 B of occupancy pyramid: `vertical_mask`, `y4`, `y2`, `l3`, `y_summary`). Auto sizing leaves 9,728 B free on the ESP8266 (8 KB streaming floor + 1.5 KB) plus the grey-OLED reserve. On the owner's board an Auto pool got 20 slots with Log to Flash on (DEVELOPMENT.md §4). Known-empty subchunks take no slot (`RESIDENT_EMPTY`).
- **Load order:** `update3DChunkStreamingImpl` picks, per step, the nearest `UNLOADED` subchunk by 3D distance from the player's subchunk, scanning the whole window; up to `stream_steps_per_tick` (default 4) steps per physics tick within the Stream Budget (default 15 ms). It ignores where the camera looks. A heavy generated subchunk costs 33–45 ms on the ESP8266 (V63bc comment). The generator runs the full 64-column terrain pass even for subchunks that end up all air.
- **Eviction:** only when free slots reach the edit reserve (4): the farthest occupied subchunk by 3D distance, excluding the player's collision envelope and slots physics touched in the last 2 s, and only if it is farther than the subchunk being loaded. A dirty victim saves its whole column first.
- **Renderer coordination:** none. All renderers (HDDA, V-Sweep, Plane SoA/AoS) read `nonempty_mask`, so an `UNLOADED` or `LOADING` subchunk is drawn as air: missing ground shows sky or terrain behind it, and nothing tells the streamer what the frame actually needed.
- **Diagnostics already there:** `[POOL]` (loads, evictions, recent reloads, thrash %), `[STALL]` (evict / ring shift / stream tick worst times), `MINESPCLONE_STREAM_STATS`, the Memory view's World pool page.

### Goals

1. The subchunks the frame needs are resident first, and the ones it does not need are evicted first.
2. Missing data is never drawn as air.
3. Less work per subchunk: no generator run for subchunks that are certainly empty.
4. Fewer frame stalls from evictions and ring shifts.
5. No storage-format change: existing worlds load unchanged. No change to physics or to V63o/p failure handling (`streaming_failure_test` keeps passing at every step).

### Milestones

Each milestone is its own release, testable alone, with its RAM cost stated for the ESP8266 (6×6 window, 144-slot maximum) and checked with `tools/sram_report.py`. ESP32 figures are larger only through `MAX_COLS_XZ` / `MAX_POOL_SLOTS`.

| Step | What | Touches | RAM (ESP8266) | Status |
|---|---|---|---|---|
| R0 | Residency metrics and hardware baseline, flashed before behaviour changes | world.h, renderers (counters), Memory view World pool page, host scripted-camera test | ~60 B; measured +90 B DRAM, +636 B IRAM | 🟡 V64a, host-tested; hardware baseline pending |
| R1 | Unknown is not air: unloaded subchunks stop rendering as air; Air / Fog setting, Air default | renderer.h (all four renderers), render_output.h, engine settings | 18 B; measured +18 B DRAM, +76 B IRAM | 🟡 V64b, host-tested |
| R2 | Column summaries and empty prediction; exhaustive host test against every preset and generator version | world.h (ring shift / reset), generator.h (read-only), streaming | 72 B; measured +78 B DRAM, 0 IRAM | 🟡 V64c, host-tested (0 wrong of 1.09 M subchunks) |
| R3 | View- and demand-aware load order: protection bubble, explicit and ray-driven demand, view cone, the rest | world.h `update3DChunkStreamingImpl`, renderers (ray requests) | measured +10 B DRAM, −5 B IRAM | 🟡 V64d, host-tested (holes per frame lower in every benchmark phase) |
| R4 | Visibility-aware eviction: clean before dirty, never below the class being loaded | world.h `evictFarthestSubChunk`, renderers (touch bits) | 36 B; measured +48 B DRAM, +5 B IRAM | 🟡 V64e, host-tested (28 slots: a full turn fills in 0.8 s); V64h: prefetch skips subchunks evicted in the last 6 s (20-slot walk reloads 18 % → 0 %, 0 B) |
| R5 | Ring-shift coordination: save the outgoing edge ahead of the shift | storage.h `serviceDirtySaveQueue`, world.h, physics.h | measured +2 B DRAM, 0 IRAM | 🟡 V64f, host-tested (a prepared shift saves nothing) |
| R6 | Shared uniform slabs (measure-first experiment) | world.h, storage.h save path, `worldSetVoxel` | TBD | ⛔ not adopted (V64g: 0.5 % of subchunks are uniform) |
| R7 | Hierarchy above the subchunk (measure-first experiment) | renderer.h, world.h | TBD | ⛔ not adopted on host numbers (V64g: −0.2..−4.7 % model ray steps); board profile optional, may move to V65 |

**Validation principle.** R0 sets the hardware baseline before any behaviour changes. Every later milestone measures its actual ESP8266 RAM cost (`tools/sram_report.py`, the Memory view) and is validated on the host and on the board as fits it; the figures above are estimates until then. R6 and R7 are adopted only if measurements show their complexity and memory cost are worth it.

**R0 — Residency metrics (baseline).** Measure before changing anything, so every later step has numbers to beat.
- Per frame, count rays (HDDA, Plane) or columns (V-Sweep) that crossed an `UNLOADED` / `LOADING` subchunk ("holes"), and keep a 144-bit "touched by the renderer" bitmap per pool slot.
- Report holes per frame, touched slots, time from a ring shift until the new edge is filled, and time to fill the view after a 180° turn: one `[RESIDENCY]` line with the `[POOL]` report, and on the Memory view's World pool page.
- Host: a new scripted-camera test (walk straight across several ring shifts, turn 180°, dig down) on the native build, with the owner's pool sizes (20 and 28 slots) and the default 5×5 window. It prints the same numbers and becomes the benchmark for R1–R5.
- Hardware: flash R0 with V63 behaviour unchanged, play the same path, keep the capture as the baseline.

**R1 — Unknown is not air.** The renderers learn to recognise unloaded space. A ray (or V-Sweep column) that reaches a subchunk whose residency is not `RESIDENT_*` treats it as unknown: with the setting on Fog it stops there and draws the fog colour (on the OLED, the fog level of the current output mode) instead of passing through.
- A setting, "Unknown chunks: Air / Fog", keeps the old look for comparison; Fog became the default on 2026-12-25 on the owner's request (Air stays one tap away). With Air, rays still pass through unknown subchunks as today, but they now know they crossed one.
- Each frame, the subchunks where rays first met unknown space are recorded in an 18-byte bitmap (6×6×4), which R0's hole count uses and R3 turns into load requests.
- R1 does not change what gets loaded: it is only about drawing and recognising unknown space. Loading in response to it is R3, a separate milestone.
- Physics is unchanged (unknown still reads as non-solid there; the spawn and collision protection already keep the player's envelope loaded).
- Renderer-only change, kept apart from streaming changes as section 9 asks.
- Validation: host pictures of a half-loaded window (`/set chunks freeze true` after a partial load) for every renderer, on TFT and OLED (`oled_gameplay_check.sh`, goldens updated only for this intended change); fps with Benchmark and `[RENDER-SPLIT]` before and after, since V-Sweep and Plane read one more byte per column.

**R2 — Column summaries and empty prediction.** When a column enters the window (world start, continue, ring shift), compute its terrain height range from `terrainHeight()` for its 64 columns: 2 bytes per column, 72 B for the window, one column per streaming step so a ring shift does not stall.
- Empty prediction: a subchunk whose bottom is above the water level and above the highest terrain of the column and its eight neighbours plus the tallest possible tree (trunk up to 7, leaves 2 above, reach 4 blocks; no trees at height 25 and above) is set to `RESIDENT_EMPTY` without running the generator. Stored records are still read first, so edited subchunks keep their data. Edge columns, whose neighbours are outside the window, are predicted only from their own range with a full margin, or not at all.
- Surface subchunks (those holding a column's top) are known before generation, for R3.
- Validation: a host test that compares the prediction with `generateSubchunk` for every preset, every generator version (0–7) and several seeds over a large area: a predicted-empty subchunk that the generator fills is a failure, whatever the count. Host timing of a sky subchunk vs a surface one; on hardware, stream-tick times in `[STALL]` against the R0 capture.

**R3 — View- and demand-aware load order.** The nearest-first scan becomes a priority scan in the same single pass over the window, fed by two kinds of demand.

*Explicit demand:*
- the protection bubble around the player (body, the subchunk below, the movement lead);
- subchunks other engine systems ask for (physics, edits, spawn, teleport).

*Ray-driven demand:*
- the renderer's rays traverse subchunks in spatial order; when a ray meets an unloaded subchunk, it requests that subchunk;
- each ray requests **only the first unloaded subchunk it meets** in a traversal, never farther ones along the same ray, even with Unknown chunks set to Air where the ray goes on;
- once the nearer subchunk is loaded, later traversals reach the next unloaded one and request it. Loading moves outwards along the rays without flooding the scheduler with distant requests.

Priority order, nearest first within each class:
1. **Player protection bubble:** keeps nearby gameplay safe.
2. **Explicit and ray-driven demand:** loads what gameplay and rendering actually need.
3. **Camera view cone** (yaw ± half FOV plus a margin, integer dot product in the XZ plane), surface subchunks (R2) before others: prepares the visible surroundings.
4. **Remaining subchunks:** background residency work.

The retry lane, the Stream Budget, the soft-low heap mode and `LOAD_QUEUED` (ESP32 worker) are unchanged.
- R1 and R3 stay separate milestones that complement each other: R1 lets the renderer recognise unloaded space, R3 makes what it found a demand signal.
- Validation: the R0 test must show fewer holes per frame and faster fill after a turn and after a shift; a host test that a ray requests only the first unloaded subchunk on its path; `streaming_failure_test` and `spawn_pool_retry_test` pass unchanged. RAM measured on the ESP8266.

**R4 — Visibility-aware eviction.** The renderer marks every pool slot it reads; two alternating bitmaps (18 B each, 36 B) mean "touched in the last N frames". Victim order:
1. never the protection envelope or a slot physics asked for recently (as now);
2. not touched lately and outside the view cone;
3. clean before dirty (a dirty victim saves its whole column, which can stall a frame);
4. lowest R3 class, then farthest.
A load may evict only a victim of a lower class than itself (it replaces "strictly farther than the candidate"), so two subchunks cannot swap places every tick.
- Validation: the R0 test with a 20-slot pool shows lower `interval-thrash` and fewer recent reloads; on hardware, `[POOL]` thrash % and `[STALL] evict` against the R0 capture.

**R5 — Ring-shift coordination.** Today a shift saves dirty outgoing columns synchronously (`[STALL] shift`).
- When the player moves toward an edge, `serviceDirtySaveQueue` saves the columns of the opposite (outgoing) edge first instead of its round-robin, so they are clean by the time the shift comes.
- The incoming edge's summaries (R2) are computed in the steps after the shift.
- FLASH FULL and the save back-off keep priority: a shift that cannot save is still refused, as in V63be.
- Validation: host test that a prepared shift performs no save; `[STALL] shift` maximum on hardware against the R0 capture.

**R6 — Shared uniform slabs (experiment).** Many subchunks may be one block all through (stone deep down, water in oceans).
- Measure first: count uniform subchunks per preset with a host tool.
- If they are common, such a subchunk points at one shared read-only slab per block kind instead of taking a pool slot; the first edit copies it into a real slot (copy-on-write). The slot index encoding has room on the ESP8266 (slots ≤ 144 of 255 values).
- Storage format unchanged: a uniform subchunk is saved like any other.
- Adopt only if the measured pool gain is worth the shared slabs' RAM and the copy-on-write risk.

**R7 — Hierarchy above the subchunk (experiment).** An empty bitmap per 2×2-column group and Y slab (a 3×3×4 grid at 6×6) would let HDDA and V-Sweep skip 16 blocks at once. The step limit already counts every cell boundary, so this saves time, not reach. Measure with Benchmark and `TRAVERSAL_PROFILE` on the ESP8266, and adopt only if frames get faster. It may move to V65 (performance laboratory).

### Order and exit criteria

- Order: R0 → R1 → R2 → R3 → R4 → R5. R6 and R7 are measured when convenient and adopted only on numbers.
- R0 should be flashed before R1 so the hardware baseline is V63 behaviour.
- V64 is done when, on the ESP8266 with the owner's pool size, the R0 path shows fewer holes per frame, faster fill after turns and shifts, lower thrash and no worse fps or stall maxima than the R0 baseline, with every existing host test passing.
- Each step is reported at the validation levels of section 10.

### Out of scope for V64

- Storage format changes (R55 records, `meta.bin`).
- Physics changes.
- New renderers; R1 only changes how unknown data is drawn.
- Bigger windows or pools: those belong to the ESP32 track (E5). V64 has to work at both sizes.

## Refactor v2 — code layout (planned 2026-12-20)

Phased plan to split `firmware/minespclone/` into `src/<area>/` folders, give every build one entry header, add a CI job for the host tests, take built binaries out of git, split the five largest headers, group globals per module and retire version-tag comments. Details, checks per phase and the owner decisions are in [`docs/REFACTOR_V2.md`](REFACTOR_V2.md). Outside the V numbering; each phase is its own PR.

## Proposed V65–V72

IMPORTANT: These are carry-forward roadmap proposals, not changelog-confirmed completed milestones.

They should remain future goals unless the repository proves otherwise.

## V65 — Performance Laboratory and World Editor

Proposed areas:
- Profiling and benchmarking.
- Traversal experiments.
- Renderer and engine diagnostics.
- Performance visualization.
- World editing.
- Scene manipulation.

## V66 — Authoritative ESP World Server

Proposed direction:
- ESP device becomes an authoritative world server.
- External clients interact with the device's world state.
- Establish a foundation for synchronized world access.

## V67 — World Import/Export and External Synchronization

Proposed direction:
- World import/export.
- External-client integration.
- World synchronization foundation.
- Compatibility with scene and world interchange formats.

Overlaps /files Stage 3 (ZIP / JSON world import, backup and restore).

## V68 — WebGL Gameplay

Proposed direction:
- Browser gameplay using WebGL.
- Improve browser-side rendering and interaction.

## V69 — Synchronized LCD Mode

Proposed direction:
- Synchronize LCD/display behavior with the wider engine environment.

## V70 — RGB565 Compression

Proposed direction:
- RGB565-oriented compression and transfer work.

A Python PX2 prototype exists (`tools/px_lab/`, RGB565 frames at 12–26% of raw; DEVELOPMENT.md "Codec lab").

## V71 — ESP-to-Browser Framebuffer Streaming

Proposed direction:
- Stream framebuffer data from ESP to browser.

## V72 — Browser-to-ESP Framebuffer Streaming

Proposed direction:
- Transfer framebuffer data from browser to ESP.

These later milestones form a possible networking, rendering, display, and framebuffer integration sequence. Their exact implementation details and dependencies remain to be specified.

# 9. Important Technical Architecture and Constraints

## Hardware environments

Known hardware and platforms include:
- ESP8266: Wemos D1 Mini, NodeMCU v3, ESP-01.
- ESP32 DevKit.
- ESP32-C3.
- ESP32-S3.
- Arduino Uno R3.
- Arduino Uno R4 WiFi (not currently available).
- HUB75 LED matrix modules.
- SSD1306 OLED.
- ILI9341 and ST7789 displays.

Some previously mentioned devices are unavailable or marked as not working. Do not assume every listed device is available for testing.

## ESP8266 memory constraints

ESP8266 is a constrained target.

Important concerns:
- Heap fragmentation.
- Stack usage.
- LittleFS transient allocations.
- Logging overhead.
- WebSocket message copies.
- Fixed-size memory pools.
- Streaming scheduler workload.

Evicting a logical pool slot does not necessarily recover heap when the entire pool is one fixed allocation.

Do not assume a desktop allocation profile represents ESP8266 behavior.

## Rendering and traversal

Historical engine work includes:
- Classic DDA.
- HDDA.
- V-Sweep hierarchy.
- H-Sweep hierarchy.
- Plane32 hierarchy.
- Vertical and horizontal sweep experiments.
- Hierarchical traversal.
- Caching and renderer performance comparisons.

Renderer changes should remain isolated from streaming reliability patches unless explicitly required.

## Storage and compression

Historical work includes:
- LittleFS.
- SPIFFS.
- Persistent subchunk records.
- Region storage.
- Save maps.
- R55 records.
- Metadata such as `meta.bin`.
- QOI-inspired streaming formats.
- LRU palette and delta compression.
- RLE and variable-length integer encoding.

Preserve storage compatibility unless a migration is explicitly planned.

# 10. Development and Validation Rules

These rules apply to all tracks.

## Distinguish implementation from validation

Never conflate:
1. Source code exists.
2. Host tests pass.
3. Native application compiles.
4. WASM build succeeds.
5. Firmware compiles.
6. Firmware runs on hardware.
7. Feature is manually validated on hardware.

Each is a separate validation level.

## Preserve known-good baselines

- Work on copies of project archives.
- Never silently overwrite the last known-good baseline.
- Keep patch bundles distinct from complete project archives.
- Apply patches to a known baseline before declaring an integrated release.
- Inspect the resulting tree and changelog.
- Verify archive integrity.

## Release numbering

- Continue existing release suffixes.
- Do not reset or reuse old version identifiers.
- Keep V, D, and W tracks independent.
- Use WITA / Asia/Makassar (UTC+08:00) for changelog timestamps. Every entry carries a date and a time, because several versions can land on the same day. If a time is unknown, write "unknown" instead of guessing.

## Code review

When reviewing AI-generated patches:
- Inspect actual files, not only the generated report.
- Verify all reported changes exist in the archive.
- Check that tests exercise the claimed behavior.
- Distinguish host mocks from actual target APIs.
- Preserve renderer and unrelated components when they are outside patch scope.
- Record unresolved issues explicitly.

## Configuration preservation

Preserve the SSD1306 defaults and pin mappings listed in the V61 section unless a newer explicit requirement supersedes them.

# 11. Current Development Status Summary

This is a summary only. The live status board is [DEVELOPMENT.md](DEVELOPMENT.md) (also rendered at `web/status.html`); the code index is [MAP.md](MAP.md).

Updated 2026-12-13 for V63gt (main was at V63gs).

| Track | Latest known state | Next priority |
|---|---|---|
| V firmware | V63gs on main. Last runs on the board: V63dp and V63dv (2026-12-10/11, ESP8266); most later work is host-validated only, except the grey OLED parts the owner confirmed (Park+write V63es, SPI transport V63fd/V63ff up to 11.43 MHz). Exact state: DEVELOPMENT.md header | Flash the current version (DEVELOPMENT.md §5, item 1) |
| V63o–q streaming | Compiled for the ESP8266 and running; retry lane and stream stats not seen on hardware | A capture with `MINESPCLONE_STREAM_STATS` |
| /files | Stage 1 verified on hardware (V63r); Stage 2 host-tested (V63bm, V63bo) | Stage 2 walk-through on the board (§5, item 4) |
| ESP32 (Lolin32) | E1/E2 written, never compiled | E0: first build and boot |
| D desktop | D3 partial; device simulator (V63gn) builds and runs with SDL2 on Linux (V63gr) | Input / runtime validation; try the device simulator interactively |
| W browser | W1 implemented; browser device simulator (V63gn) not built yet | Manual browser check; first Emscripten build of `build-sim.sh` |
| Display/UI | Boot-time display detection, OLED-only gameplay, grey OLED in the firmware (section 11b), USB keyboard host (V63gm, host only) | Hardware checks listed in DEVELOPMENT.md §5 |
| V64 | Plan written (section 8): R0–R7 | R0: residency metrics and a hardware baseline |
| V65–V72 | Proposed roadmap | Define scope when ready |

## Immediate work priorities

The ordered list is DEVELOPMENT.md §5 ("Next up"); in short:

### Priority 1 — Hardware runs of the current version
- Flash the current version: Memory view pages, log conversion, grey gameplay start, Mux high 48 with Mux low 16, USB keyboard on D8/D3.
- OLED retry on the D2/D1 board (boot lines, `[FPS]`, `[RENDER-SPLIT]`, `[LOG-TIME]`).
- A capture with `MINESPCLONE_STREAM_STATS` for V63p.

### Priority 2 — /files Stage 2 and the ESP32
- /files Stage 2 walk-through on the board (no world running, then read-only during play).
- ESP32 E0: first compile and boot on the Lolin32.

### Priority 3 — V64 R0
- Residency metrics and the scripted-camera host test; flash R0 for a V63-behaviour baseline before R1 changes anything.

### Priority 4 — Desktop and Browser
Continue their independent milestone validation without assuming that firmware validation proves native or WASM correctness.

# 11b. Display experiments (V63ah onward)

- OLED gameplay path, Display Settings and the OLED output modes: OLED-only gameplay runs on hardware; fps per output mode not compared yet.
- Candidate light modes not built yet: height, chunk map, directional light, texel grid, temporal dither.
- **Grey (multi-bit) OLED is in the firmware**, no longer only an example. The owner asked for it in V63dz as Others > Experimental > OLED Special Mode (OLED-only boards). Since then:
  - 1–4 bit planes, each at its own contrast; transports I2C, SPI (I2C generated by the dual-line SPI FIFO, 7-byte blocks) and SPI Async (Timer1);
  - a tuning demo with a live HUD, saved to `/oled2.cfg` only after "Apply settings? Yes" (V63ea);
  - Mux sync "Park" and "Park+write" as a vsync, with HUD rows parked, and Mux high 16..64 (V63gs);
  - grey gameplay with the 4x2 Bayer shade (V63go);
  - the owner's settings as the defaults (V63fk).
- Confirmed on the owner's hardware: Park+write (V63es); the SPI transport by logic-analyzer capture at 400 kHz (V63fd) and by the owner up to 11.43 MHz (V63ff, V63fg).
- Not yet confirmed on hardware: Mux high (V63gs), grey gameplay since the V63fu–V63fy RAM changes, the newest tuning demos.
- `examples/oled_2bit_test/` stays for its own host tests.
- Done since: OLED saved-log viewer (V63an–V63ao) and the table-driven menu (V63ak–V63am).

# 12. Core Project Principle

Minespclone is developed as a family of related environments and tools, not a single linear firmware project.

The firmware engine, native desktop application, browser/WASM simulator, display interfaces, and filesystem workbench can evolve in parallel.

Their integration must be deliberate, tested, and documented.

**Preserve the distinction between proposed, implemented, tested, and hardware-validated work.**

This roadmap is the shared project context for future development sessions. Update it when a milestone is verified, a branch changes scope, or a new parallel track is introduced.