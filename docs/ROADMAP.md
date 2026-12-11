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

Purpose:
- Introduce sparse chunk/subchunk residency.
- Avoid requiring the entire world to remain resident in memory.
- Establish a foundation for scalable world streaming.

SSD1306 support was explicitly treated as a prerequisite before advancing to V62.

## V63 — Streaming and Persistence

**Status: Active development line**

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

### V63n — Last known merged baseline

**Status: Last known full-project baseline**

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

**Status: Patch implementation reported and tested natively**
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

**Status: Candidate patch, merged into the tree; hardware validation pending**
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
- ESP8266 compilation: pending.
- ESP32 compilation: pending.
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

Preserve the 128×64 layout and configuration defaults specified under V61.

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

**Status: Stage 1 implementation, merged into the tree; hardware validation pending**
**Timestamp:** 2026-12-07 23:34 WITA (UTC+08:00; patch ZIP build time)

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

**Status: Implemented; host tests reported passing; real ESP build pending**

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
- Test actual `Dir` and `File` APIs against the installed ESP8266 Arduino core.
- Verify `beginResponse(LittleFS, ...)` compatibility with the actual ESPAsyncWebServer version.
- Measure memory consumption for large downloads and exports.
- Avoid duplicate paths when selecting both a directory and one of its children.
- Validate large-world exports in a real browser.

Host/mock tests are not equivalent to ESP firmware compilation or hardware validation.

## Future Filesystem Workbench Stages

These are planned directions, not completed features.

Potential later stages:

1. File operations:
   - Copy.
   - Move.
   - Rename.
   - Delete.
   - Directory creation.
   - Controlled formatting.

2. Import/export:
   - ZIP import and extraction.
   - ZIP export.
   - JSON world interchange.
   - Scene import/export.

3. World inspection:
   - Inspect region and subchunk records.
   - Inspect metadata.
   - Visualize world structure.
   - Import scenes for map inspection.

4. Additional maintenance tools:
   - Storage diagnostics.
   - File consistency checks.
   - Backup and restore workflows.

These stages should receive explicit scope and validation criteria before implementation.

# 8. Historical Proposed V64–V72 Roadmap

IMPORTANT: These are carry-forward roadmap proposals, not changelog-confirmed completed milestones.

They should remain future goals unless the repository proves otherwise.

## V64 — Intelligent Chunk Residency and Hierarchy

Proposed areas:
- Visibility-aware chunk priorities.
- Hierarchical traversal and skipping.
- Demand-driven loading.
- Better renderer/world coordination.
- Smarter residency decisions.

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

| Track | Latest known state | Next priority |
|---|---|---|
| V firmware | V63p candidate | ESP8266 compile and hardware validation |
| V63q tools | Stage 1 filesystem browser, merged into the tree | ESP compile and hardware test |
| D desktop | D3 partial | Input/runtime validation |
| W browser | W1 implemented | Manual browser validation |
| Display/UI | Historical integrations in V63n | Continue target-specific work |
| V64–V72 | Proposed roadmap | Define scope when ready |

## Immediate work priorities

### Priority 1 — V63p hardware validation
- Compile with diagnostics disabled.
- Compile with `MINESPCLONE_STREAM_STATS` enabled.
- Verify ESP8266 API compatibility.
- Flash and inspect boot logs.
- Measure free heap and stack.
- Test chunk loading and failure recovery.
- Test LittleFS behavior under actual storage load.

### Priority 2 — V63q Stage 1
- ✅ 600-entry display-cap boundary corrected and tested (608 and 609 entries).
- ✅ Export completeness tested against a fake paginated listing.
- Compile against actual ESP libraries.
- Test browser download and export behavior.
- Validate actual R55 inspection.

### Priority 3 — Desktop and Browser
Continue their independent milestone validation without assuming that firmware validation proves native or WASM correctness.

# 11b. Display experiments (V63ah-V63aj)

- OLED gameplay path, Display Settings and 13 OLED output modes exist and are host-validated; hardware pending.
- Candidate light modes not built yet: height, chunk map, directional light, texel grid, temporal dither.
- Experimental 2-bit OLED (`examples/oled_2bit_test/`): I2C generated by the SPI dual-line FIFO, two bit planes at full and half contrast, asynchronous Timer1 refill, optional `0xA8` re-write as a VSYNC trick. Promote it into the firmware only after hardware validation (bit order, line hold between chunks, I2C speed tolerance, contrast banding).
- Not started: saved-file log viewer on the OLED; table-driven menu refactor.

# 12. Core Project Principle

Minespclone is developed as a family of related environments and tools, not a single linear firmware project.

The firmware engine, native desktop application, browser/WASM simulator, display interfaces, and filesystem workbench can evolve in parallel.

Their integration must be deliberate, tested, and documented.

**Preserve the distinction between proposed, implemented, tested, and hardware-validated work.**

This roadmap is the shared project context for future development sessions. Update it when a milestone is verified, a branch changes scope, or a new parallel track is introduced.