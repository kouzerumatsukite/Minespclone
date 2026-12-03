# Legacy Renderer Experiments — V8–V49

**Source:** `Downloads.zip`, containing historical single-file Arduino `.ino` snapshots  
**Snapshot range:** 2026-11-28 through 2026-11-29  
**Timestamp provenance:** ZIP entry modification timestamps; timezone unspecified  
**Integrated into project history:** 2026-12-03 17:13:21 WITA (UTC+08:00)
**Comparison method:** adjacent available source snapshots were compared to reconstruct the implementation progression. These timestamps identify the archived file snapshots, not independently confirmed release or commit times.

This document preserves the renderer research that preceded the later modular firmware and renderer architecture. The archive contains 41 entries representing 39 distinct source snapshots. The three V43 files are byte-identical copies of the same snapshot.

## Reconstructed timeline

Times below are copied from each `.ino` entry's ZIP metadata. ZIP DOS timestamps have two-second precision and do not encode a timezone.

### 2026-11-28 — Vertical sweep, hierarchy, and plane traversal

| Snapshot | ZIP timestamp | Source-derived change |
|---|---:|---|
| **V8 — Vertical Sweep** | 14:39:54 | Baseline vertical-sweep renderer. Screen columns use XZ traversal while projected vertical intervals are resolved in screen-row order, avoiding a separate full 3D ray traversal for every pixel. |
| **V9 — Fixed Sweep** | 14:50:58 | Reworked sweep traversal around fixed-point state, including Q-format position/direction values, reducing floating-point work in the traversal path. |
| **V10 — Sky Retirement** | 15:09:30 | Added early retirement for rays/scanlines that cannot reach geometry because their projected traversal has passed the useful sky/world interval. |
| **V11 — Packet Sweep** | 15:18:24 | Added packet-level rejection so groups of screen rays can be rejected using shared conservative bounds instead of testing every lane independently. |
| **V12 — Hierarchical** | 15:39:10 | Added hierarchical occupancy information and analytical boundary-crossing advancement to skip empty spatial regions more efficiently. |
| **V13 — Adaptive** | 16:10:10 | Added adaptive hierarchy probing, sampling occupancy at a coarser cadence when the current traversal pattern makes detailed probing less useful. |
| **V13 fix** | 16:14:00 | Compatibility correction adding declarations needed by Arduino's automatic prototype generation; no new renderer algorithm is implied by this snapshot name. |
| **V14 — Multilevel** | 16:24:40 | Replaced the adaptive hierarchy experiment with explicit multilevel occupancy summaries (8×8, 4×4, and 2×2 XZ levels). |
| **V15 — HDDA** | 16:40:00 | Introduced hierarchical 3D DDA traversal, including empty-cube detection and cube-level skipping. |
| **V16 — Merged** | 16:51:22 | Consolidated the preceding traversal work into a merged snapshot. Treat this as an integration milestone rather than a separately named new algorithm. |
| **V18 — Shared Hierarchy** | 16:58:50 | Shared hierarchy configuration between traversal modes while retaining the existing mode-selection compatibility. |
| **V19 — Horizontal Packet** | 17:39:06 | Added a horizontal packet-sweep experiment: lanes share vertical-slab work while retaining lane-specific XZ crossing state and directional masks for empty-run skipping. |
| **V20 — Dual Storage** | 17:57:56 | Added optional directional sidecar storage, allowing X/Z directional summaries to be stored or reconstructed from the compact vertical occupancy representation, with allocation behavior considered. |

### 2026-11-28 — Direct empty-run skipping and Plane Sweep

| Snapshot | ZIP timestamp | Source-derived change |
|---|---:|---|
| **V21 — Direct Run** | 21:04:58 | Added `horizontalRunCount()` to calculate an empty horizontal run directly rather than advancing through each empty step individually. |
| **V22 — SWAR** | 21:09:46 | Added a SWAR (SIMD Within A Register) implementation for horizontal occupancy extraction, retaining a scalar path for comparison. |
| **V23 — Collective FIFO** | 22:32:54 | Added an experimental collective/FIFO-oriented rendering path and grouped lanes by shared starting XZ chunk so occupancy-summary work could be reused. |
| **V24 — Multilevel Benchmark** | 22:51:54 | Added a multilevel benchmark interface with selectable presets, run/stop controls, result collection, and result-copy support. |
| **V25 — Plane Sweep** | 23:06:34 | Introduced Plane Sweep: packets of rays are organized around shared plane/slab traversal rather than treating each screen column as an entirely independent sweep. |
| **V26 — Incremental Plane** | 23:25:32 | Added incremental Plane Sweep state, retaining minor-axis event phases relative to slab exits to avoid restarting that work at every slab. |
| **V27 — Plane Footprint** | 23:35:36 | Added conservative packet-footprint rejection, combining the occupied region covered by a group of lanes before performing more detailed lane work. |
| **V28 — Pruned** | 23:51:42 | Pruned experimental horizontal-packet and directional-storage code, simplifying the active renderer choices to the core HDDA, Vertical Sweep, and Plane Sweep paths. |
| **V29 — Voxel Cache** | 23:54:20 | Added a frame-local direct-mapped cache to Plane Sweep for voxel/occupancy lookup reuse, with configurable cache sizing for comparison. |

### 2026-11-29 — Cache/layout experiments and traversal acceleration

| Snapshot | ZIP timestamp | Source-derived change |
|---|---:|---|
| **V31 — Dual Cache** | 00:08:10 | Added separate cache paths for occupancy/hierarchy and material-related lookups, with configurable sizes and hit/miss statistics. |
| **V33 — Lane Compression** | 00:27:02 | Compressed Plane Sweep lane state into a 32-byte `PlaneLane` structure, reducing per-lane storage and reconstructing some direction information when needed. |
| **V34 — Packet Width** | 00:32:06 | Made Plane Sweep packet width configurable (4, 8, 16, or 32 lanes). |
| **V36 — Plane Jump** | 00:51:24 | Added per-lane empty-cube jumping so traversal can skip bounded empty spans without repeating ordinary occupancy/cache checks at every step. |
| **V37 — Vertical Retirement** | 01:03:54 | Added early vertical retirement using resident-world Y bounds, rejecting rays that cannot intersect the occupied vertical interval. |
| **V39 — Analytical Cube** | 01:15:04 | Added analytical batched cube-exit calculations to advance across multiple boundary events while preserving traversal tie ordering. |
| **V39b — Analytical Cube Fix** | 01:17:46 | Arduino prototype-generation compatibility fix, including an explicit declaration for `CubeExit`; this is a build-compatibility snapshot, not a new traversal method. |
| **V40 — Fast Cube8** | 01:28:06 | Added a specialized fast path for the common 8-cube case using bounded 32-bit arithmetic. |
| **V41 — Fast Jump Merged** | 01:38:54 | Integrated the specialized 8-cube fast path into the broader traversal implementation. |
| **V42 — Lane Workspace** | 01:50:14 | Added a resizable lane workspace shared by the Plane Sweep specializations, reducing duplicated allocation/workspace handling. |
| **V43 — Benchmark Camera** | 01:57:24 | Added camera save/restore through browser controls, transferable camera tokens, and movement freezing during benchmark runs so tests can use repeatable viewpoints. |
| **V44 — Plane IRAM** | 02:03:16 | Added an experiment for Plane Sweep instruction placement in IRAM versus flash. |
| **V45 — Row Rejection** | 02:10:06 | Added early scanline rejection using shared vertical direction and resident-world Y bounds. The snapshot returns the IRAM placement default to the flash baseline. |
| **V46 — Traversal Profiler** | 02:29:06 | Added detailed traversal counters covering rows, rejected rows, rays, visits, cache behavior, cube jumps, iterative/batched events, and skipped planes. |
| **V47 — Exact Reciprocal** | 02:39:24 | Added an exact 32-bit reciprocal implementation as an alternative to division-based calculation. |
| **V48 — Newton Reciprocal** | 02:54:34 | Added a division-free Newton reciprocal experiment using 128 normalized reciprocal seeds stored in flash (512 bytes). |
| **V49 — Axis Selection** | 03:01:28 | Added horizontal-first axis selection before comparing the vertical event, while retaining the established Y/Z/X event tie priority. |

## Architectural observations

### The traversal strategy evolved in stages

1. **Per-column vertical sweep:** share XZ traversal across screen rows.
2. **Fixed-point and scanline retirement:** reduce arithmetic cost and stop work that cannot contribute visible geometry.
3. **Packet rejection:** use conservative shared bounds to reject multiple rays together.
4. **Hierarchical occupancy:** skip empty regions at progressively finer spatial scales.
5. **HDDA and cube skipping:** traverse empty 3D regions hierarchically.
6. **Plane Sweep:** organize work around shared plane/slab events across packets of rays.
7. **Analytical advancement and specialization:** replace repeated boundary stepping with bounded calculations and common-case fast paths.
8. **Profiling and reciprocal experiments:** measure internal traversal work and reduce expensive arithmetic.

### Memory-layout milestone: V33

The V33 source defines a compact `PlaneLane` with a compile-time size assertion of 32 bytes. This is a concrete data-layout milestone: packet traversal state was deliberately packed rather than expanded into a larger collection of per-lane fields.

### Measurement milestone: V46

The profiler moved evaluation beyond frame rate by exposing internal work counts. This made it possible to distinguish a faster renderer caused by fewer visited cells from one caused by cheaper arithmetic or cache reuse.

### Reproducibility milestone: V43

Camera state could be saved and restored, and movement could be frozen during benchmark runs. This supports repeatable performance comparisons at the same viewpoint.

## Archive coverage and limitations

- The supplied archive contains **41 ZIP entries** and **39 distinct source snapshots**.
- The three `minespclone_43_benchmark_camera*.ino` entries have identical SHA-256 content; they are duplicate copies of one V43 source snapshot.
- V17, V30, V32, V35, and V38 are not present in the supplied archive. Their changes are not reconstructed here.
- V13 fix and V39b are retained as separate compatibility snapshots because they are present in the archive.
- The archive begins at V8; it does not contain earlier snapshots.
- The `.ino` files are complete snapshots. The descriptions above summarize differences between available snapshots and do not imply that every experiment was retained in later versions.
- ZIP timestamps are file modification metadata, not confirmed release times. They have no timezone field; do not append `WITA` or another timezone without independent evidence.
