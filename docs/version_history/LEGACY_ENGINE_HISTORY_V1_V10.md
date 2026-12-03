# Early Engine History — Project V1–V10

**Source:** `Arduino.zip`, containing historical project folders with single-file Arduino `.ino` snapshots and a repeated Fritzing `Layout.fzz`  
**Snapshot range:** 2026-11-27 through 2026-11-29  
**Timestamp provenance:** ZIP entry modification timestamps; timezone unspecified  
**Integrated into project history:** 2026-12-03 17:20:01 WITA (UTC+08:00)  
**Method:** source snapshots were inspected and compared in project order. Exact SHA-256 matches were used to cross-reference later snapshots against `Downloads.zip`. ZIP timestamps are file modification times, not confirmed release or commit times.

This document records the earliest recovered project snapshots. Its **project version numbers** are distinct from the later **renderer experiment numbers** documented in [LEGACY_RENDERER_EXPERIMENTS_V8_V49.md](LEGACY_RENDERER_EXPERIMENTS_V8_V49.md). For example, project V8 is not renderer experiment V8.

## Reconstructed project timeline

### 2026-11-27 — Initial engine

| Project snapshot | ZIP timestamp | Source-derived changes |
|---|---:|---|
| **Project V1 — Initial voxel engine** | 22:56:00 | Initial ESP8266/ST7735 voxel sandbox. The source documents a 160×128 landscape display with a 160×112 3D viewport and 16-pixel HUD; a sparse 8×8×8 subchunk slab pool; toroidal XZ chunk-column streaming; deterministic procedural terrain; LittleFS dirty-only persistence for modified columns; compile-time-specialized hierarchical 3D DDA renderers for world heights 16, 24, and 32; RGB565 strip rendering; EEPROM settings; AP/STA Wi-Fi; browser WebSocket first-person controls; and simultaneous serial controls. Its documented working-set estimate is about 24.6 KiB, including a 56-slot subchunk pool. |

### 2026-11-28 — Browser rendering, residency, and traversal

| Project snapshot | ZIP timestamp | Source-derived changes |
|---|---:|---|
| **Project V2 — WebGL/server modes** | 06:08:04 | Changed the display target to 128×128 and introduced `play_mode` with three choices: LCD-only remote control, browser/client physics plus WebGL rendering, and LCD plus server. Added embedded WebGL shaders/client rendering, server telemetry, chunk/voxel synchronization packets and queues, and browser menu synchronization with the device menu. |
| **Project V3 — Interlaced LCD and pool resizing** | 06:56:38 | Added the persisted `interlaced_lcd` option for alternating/interlaced LCD rendering. Added runtime resizing of the subchunk DRAM pool to match the configured slot count, plus adaptive chunk-transfer pacing that slows when free heap is tight. |
| **Project V4 — 3D subchunk streaming** | 07:41:26 | Reworked residency from loading/unloading whole vertical columns to loading individual 8×8×8 subchunks around the player's 3D position. Added per-subchunk LittleFS restoration, generation clipped to the requested Y slice, empty-sky subchunk tracking, distance-based loading/unloading with hysteresis, and farthest-first eviction. The embedded browser page was simplified from the earlier WebGL renderer/world-sync client to a remote-control interface; related chunk/voxel streaming queue paths were removed from this snapshot. |
| **Project V5 — Greedy residency** | 07:49:42 | Changed the 3D streamer to retain loaded subchunks instead of proactively unloading them. It loads nearest candidates across the active world and evicts farthest subchunks only under pool-reserve or low-heap pressure, aiming to maximize resident view distance. |
| **Project V6 — Y-slab DDA** | 13:09:40 | Reorganized ray traversal into horizontal Y slabs: advance the Y boundary at slab level, then perform a pure 2D XZ DDA inside the slab. Shared Y-axis setup is computed once per scanline rather than repeating the full three-axis event comparison for every traversal step. |

### Project snapshots that bridge into the renderer experiment series

| Project snapshot | ZIP timestamp | Renderer-series relationship |
|---|---:|---|
| **Project V7 — Vertical Sweep checkpoint** | 15:18:36 | Contains the experimental fixed-point vertical-sweep renderer: one XZ DDA per screen column, with projected Y intervals tested against occupancy masks. Its source is byte-identical to renderer experiment V11 (`minespclone_11_packet_sweep.ino`) in `Downloads.zip`. Renderer experiments V8–V10 occurred between project V6 and this checkpoint and are documented in the renderer history. |
| **Project V8 — Shared-hierarchy checkpoint** | 17:13:32 | Its source matches renderer experiment V18 (`minespclone_18_shared_hierarchy.ino`) except for an added `#pragma GCC optimize("O2")` line. It is a checkpoint of that renderer lineage, not a separate traversal algorithm. |
| **Project V9 — Multilevel benchmark checkpoint** | 22:52:12 | Byte-identical to renderer experiment V24 (`minespclone_24_multilevel_benchmark.ino`): the multilevel benchmark interface with selectable presets, run/stop controls, result collection, and camera-frozen benchmark workflow. |
| **Project V10 — Axis-selection checkpoint** | Nov 29 · 03:01:36 | Byte-identical to renderer experiment V49 (`minespclone_49_axis_selection.ino`), including the Plane Sweep and HDDA paths, lane workspace, traversal profiling, reciprocal experiments, and horizontal-first axis selection with the established Y/Z/X event tie priority. |

## Archive observations

- `Arduino.zip` contains **30 ZIP entries**: ten project `.ino` snapshots, ten folder entries, and ten copies of `Layout.fzz`.
- All ten `Layout.fzz` entries have identical SHA-256 hashes, so the archive contains one repeated hardware-layout artifact rather than ten distinct layout revisions.
- Project V7, V9, and V10 are byte-identical to renderer experiments V11, V24, and V49 respectively.
- Project V8 differs from renderer experiment V18 only by the added `#pragma GCC optimize("O2")` line.
- Project V1–V6 are earlier than the renderer experiment archive's first available V8 snapshot.
- The `.ino` files are complete source snapshots. The descriptions summarize observed source changes; they do not imply every intermediate experiment was retained in later releases.
- ZIP timestamps have two-second precision and no timezone field. Do not append WITA or another timezone without independent evidence.
