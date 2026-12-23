# H-Sweep optimization (22 Dec 2026, WITA)

Baseline V64da, `a3896d2ea3d58e3639bc1c3d3796db62744a3099`, contains the restored H-Sweep from #147. The goal is to accelerate it without changing the ray event budget, materials, fog, glass, rendering, world storage, existing renderer IDs or defaults.

## Findings

The original shared-Y traversal resolved the same ring column and checked its 8/4/2 summaries repeatedly per lane. It also gathered directional occupancy lines from vertical masks every time it needed a run. In the baseline frozen NoSDK H-Sweep CPU profile, `chunkCoarse` accounted for 6.79% of profiler instruction hits, `chunkVertical` 3.33%, chunk-inline checks 3.02% and `getRingColumn` 2.96%; these are profiler hits, not direct physical board timing.

Three changes are independently useful:

1. Bounded 32-bit boundary arithmetic avoids most 64-bit multiply and avoids division when the complete capped run fits.
2. A scanline-local direct-mapped eight-entry cache contains exact 8×8 XZ occupancy at one Y, with a complete chunk/Y key and data/unknown bits. A full packed or extended record is gathered using aligned words and a four-byte bit compression. Exact binary uses its accessor and inline is uniform. An X run reads the cached row and a Z run transposes just that column. No per-subchunk mask duplication. Unknown Fog stops before traversal; unknown Air still records each lane's first hole.
3. An empty square can batch both X and Z events until the first 8×8 square or Y-slab exit, respecting Y > Z > X ties; the original step budget is charged, and insufficient budget or infinite exit falls back to the ordinary bounded run. This preserves the independent per-pixel result.

All cache entries reset every rendered scanline; no cross-frame cache or new heap allocation. The cache key uses local X/Z byte column coordinates plus Y; world shifts cannot invalidate it during a row. The original 16-lane AoS working buffer remains shared. The optimized H-Sweep metrics report tile cache fills/reuse, fine occupancy probes, and counted boundary events; obsolete per-4×4/2×2 hierarchy and cube-exit visualizations are unavailable for H-Sweep.

## Native counters and correctness

`tools/hsweep_bench.cpp` runs 9/12-column windows, three presets, seeds 1/42, binary+inline off/on, 12 viewpoints with Air/Fog. 24 configurations, 24 measured frames each, 576 frames per variant. It performs actual renders; profile counters are instrumented, not a timing claim. [CSV](benchmarks/hsweep_opt_native.csv).

| Variant | Traversal visits | Ring lookups | Pixel hashes, boundary events and hit counts |
|---|---:|---:|---|
| Baseline | 140,792,753 | 45,821,784 | reference |
| Faster arithmetic | 140,792,753 | 45,821,784 | exact |
| 4 cached slices | 138,971,760 | 7,266,636 | exact |
| 8 cached slices | 138,971,760 | 3,399,301 | exact |
| 8 slices + square jump | 80,406,980 | 3,399,301 | exact |
| 8 slices + square jump + aligned reads | 80,406,980 | 3,399,301 | exact |

Boundary events 164,292,860 and true hit count 5,168,234 for each variant. 24 aggregate image hashes agree exactly; separate narrow and wide sanitizer fixtures compare every pixel against Plane AoS on 124 frames each, including glass through existing regressions, Fog/Air, interlace, above-world eye, binary and inline states. Explicit helper tests cover all four-bit word patterns and bit positions, saturated event arithmetic and step counts. Real WASM wide-coordinate and long axial event checks, native diagnostics and UI remain supported.

## Actual ESP8266 NoSDK espemu

160 MHz CPU / 80 MHz flash, TFT, same pinned Riverlands 9×9 / 212 pairs. Freeze after 31 virtual seconds; same pose at (26.5, 21, 30.5), 173 data / 130 empty / 21 unloaded. Default storage: 392/424 occupied units, 16 free whole pairs, 9,164 B free heap. Scratch builds with exact binary + inline enabled: 371 units, 26 free whole pairs, same free heap and resident counts. No shipping defaults changed. FPS and frame milliseconds averaged from reported intervals, not true per-frame p95 or physical board timing.

| Variant (AoS then H-Sweep) | H-Sweep ms/frame | H-Sweep FPS | Plane AoS ms/frame |
|---|---:|---:|---:|
| Baseline |236.46|4.20|164.57|
| Faster boundary arithmetic |212.17|4.70|164.58|
| 4 cached slices |182.05|5.50|164.43|
| 8 cached slices |180.16|5.60|164.50|
| 4 slices + square jump |180.26|5.50|164.26|
| 8 slices + square jump |178.34|5.60|164.26|
| **8 slices + square jump + aligned reads (selected)** | **174.93** | **5.70** | **164.68** |
| Inline arithmetic + gated jumps |153.94|6.50|173.47|
| Inline arithmetic, every empty-square jump |157.10|6.40|173.65|
| Gated jumps, outlined arithmetic |169.61|5.90|164.68|

The fully inlined alternatives speed H-Sweep more, but Plane AoS slows by around 5.4% at matching camera/residency despite no source change to that renderer. This is consistent with Xtensa flash instruction-layout/cache effects, not an isolated measurement of cache misses. Gated outlined jumps are a promising small follow-up, but the selected variant has broader validation and preserves the other renderers in the five-mode control. Keep the larger inlined versions experimental.

Same two-mode frozen control: selected H-Sweep 26.0% lower average frame time (236.46→174.93 ms). Baseline 4.20→5.70 FPS (+35.7%). Binary+inline case (H-Sweep only, same compressed residency across variants): 331.16→220.28 ms (33.5% lower), 3.00→4.50 FPS (+50%). The 4/8-entry jump candidates measured 224.92/224.51 ms in compressed mode.

A separate full five-mode run reproduces the original #147 order (warm caches and renderer ordering affect absolute sample times):

| Renderer | Baseline ms | Selected ms | Baseline FPS | Selected FPS |
|---|---:|---:|---:|---:|
| HDDA |149.79|150.02|6.70|6.70|
| Y-Sweep |39.35|39.26|25.40|25.50|
| Plane SoA |134.21|134.30|7.50|7.40|
| Plane AoS |118.23|118.31|8.50|8.50|
| H-Sweep |232.74|186.33|4.30|5.40|

No material frame-time regression in the other four modes in this control (all changes <0.3%). H-Sweep 19.9% lower average time and 25.6% more FPS, rather than assuming the 35.7% two-mode gain generalizes. [Raw interval-average CSV](benchmarks/hsweep_opt_espemu.csv).

### Memory, compile and reproduction

The actual final NoSDK build reports IRAM 30,156 / 32,768 B (+384), DRAM 11,968 B unchanged, IROM 375,164 B (+336). Compiler `-fstack-usage` reports H-Sweep frame 304→416 B (+112) and out-of-line tile builder 48 B; engineRenderViewport frame stays 640 B. Cache entries occupy 128 B on ESP8266, not per chunk. The 6,144 B reserved stack and gameplay heap are unchanged. Compiler frames are not runtime stack watermarks; physical device validation remains open. There is no new pool allocation.

Build the older and candidate commits with the usual NoSDK 160/80 TFT configuration, package each ELF as a 4 MiB flash image and create nm.txt. Run:

```sh
python3 tools/espemu_renderer_bench.py OUTDIR --emu=/path/to/esp8266emu \
  --downs=5 --seg=9 --tp=26.5,21,14.5 --yaw=3142 --pitch=-300 --freeze --modes=3,4
# Full five-mode comparison:
python3 tools/espemu_renderer_bench.py OUTDIR --emu=/path/to/esp8266emu \
  --downs=5 --seg=7 --tp=26.5,21,14.5 --yaw=3142 --pitch=-300 --freeze --hsweep
```

For the compressed comparison enable `world_binary_pool_enabled` and `world_inline_pool_enabled` initializers in scratch copies only before building and use `--modes=4`. The shipped switches stay off.

Native counter sweep (copy the benchmark tool into the pinned baseline for comparison):

```sh
g++ -std=gnu++17 -O2 -DENGINE_SMALL_POOL -I. tools/hsweep_bench.cpp -o /tmp/hsweep_bench -lm
mkdir -p /tmp/hsweep-repro
(cd /tmp/hsweep-repro && /tmp/hsweep_bench >bench.log 2>counts.csv)
```

The harness deletes local `saves`; use only a disposable working directory. These results are one frozen espemu game scene plus native stress/fixture coverage, not a physical ESP8266 benchmark or universal performance promise.

## Cache-hit-rate diagnostics (Render Lab only)

Select **H-Sweep → Y-slice cache hit rate**. This shows the percentage of
actual slice-cache lookups that hit for each screen pixel. Red is 0%, amber
50%, cyan 100%; dark means there were no lookups. The accompanying column
graph sums the original counts (not the average of per-ray percentages) and
marks each 16-pixel packet boundary. Hover a screen column to see its exact
hits, fills and weighted rate. The existing RGB diagnostic now labels blue as
Y-slice fills and gray as fine occupancy tests.

Published V64db reference: Riverlands, seed 42, generator 7, 31-column window,
1,024 requested pairs, 255 ray steps, 16 lanes, clouds/Fog off, eye
(124.5,23,124.5) in window space, yaw 0, pitch −0.29. After 180 stationary
streaming steps, one frame measured 205,876 hits and 25,115 fills (89.1%
weighted). Column 0 hits 13.2%; columns 16–112 at packet starts hit
50.7/48.1/39.8/32.6/32.4/29.2/25.4%, versus 92.5% weighted across all
non-packet-start columns. The visible stripes therefore identify remaining
packet-start misses; the current implementation does not clear its cache
between packets, but traversal of prior packets can displace the entries
needed by the next packet. Every screen row still starts cold. This is a
diagnostic, not a persistent cache implementation or speed claim.

The new WASM output reuses the existing four-channel diagnostic scratch buffer
for [fills,hits,0,0]; no new framebuffer/heap/firmware allocation, no extra
renderer pass. Tests compare every pixel's count against the established
fill/hit outputs across presets and interlace/Fog settings, verify the weighted
column counts and no-lookups case, and check that the original RGB diagnostic
and textured output are unchanged.

## Research: large browser-only carryover prototype (superseded below)

The first H-Sweep slice cache had eight entries shared by every lane of a
scanline. Later parts of each 16-ray packet evicted slices needed by the next
packet. Like Plane's browser proofs, the initial Render Lab candidate used a 1,024-entry
direct-mapped row table (multiplicative high-bit hash) and a separate
1,024-entry four-way history used only for screen column x=0. The row table
resets each visible row; the first-column history intentionally survives
scanlines and frames. Every history hit validates the current ring column,
unknown/air state, format/sibling tag and existing slot revision; the current
resident is touched and its pointer reacquired. Inline records use their
exact inline reference. No cached pointer, material or entire world-space
record survives across frames. This also fixes a related Plane-history
identity gap: two binary siblings share a slot revision. Plane's revision
now includes the format/half tag, preventing stale proofs when a ring remap
maps the same local proof key to the other sibling.

Same published V64dc reference camera used above; each measured warm frame
comes from actual WASM with matching texture pixels, ray boundary events,
fine occupancy probes and material reads.

| Metric | Before | After |
|---|---:|---:|
| Slice fills | 25,115 | 6,598 |
| Slice hits | 205,876 | 224,393 |
| Overall weighted cache hit rate | 89.1% | 97.1% |
| x=0 slice fills | 895 | 0 |
| x=0 weighted hit rate | 13.2% | 100% |
| Packet-start slice fills (all 8 starts) | 8,835 | 307 |

The first-column history alone fills 208 slices on the first frame of the
earlier mixed-hash variant; warm frames have zero x=0 fills in this scene.
Frame texture parity, first-column foreground mining, changing camera and
ring origin, binary/inline switches, and fresh-world replacement are tested.
Other scene geometries can still have misses or conflicts; 100% x=0 is the
measured warm reference, not a guarantee. [Column data](benchmarks/hsweep_carry_columns.csv)
include the mixed-hash candidate shown in the initial side-by-side diagnostic.

WASM-only static scratch cost: 16,384 B row table, 24,576 B edge entries and
256 B round-robin cursors = 41,216 B (~40.25 KiB). This is browser static RAM,
not a larger firmware pool, per-subchunk overhead or new per-slot revision
metadata. The existing browser revision array is reused. In that initial prototype the ESP8266, native firmware and desktop paths
retained their existing scanline-local eight tiles. An interleaved Node/WASM run (ten 20-frame averages per build, same view)
measured median 5.74 → 5.73 ms/frame, with substantial host timing variation.
This is a reduction in actual slice construction, not a meaningful FPS gain.

### NoSDK cache-size exploration

Same frozen Riverlands settings as the optimization's two-mode control,
pinned V64dc, ESP8266 NoSDK 160/80 MHz, 212 pairs, 173 data/130 air/21 unloaded,
16 free whole pairs and 9,164 B game heap. Four variants run in actual espemu.
Native 576 frames per variant across the earlier 24 configurations, exact
aggregate framebuffer hashes, events, hit counts and visit counts in every
variant. [Native counters](benchmarks/hsweep_carry_native.csv) ·
[Emulator data](benchmarks/hsweep_carry_espemu.csv).

| Row cache tiles | Native slice fills | H-Sweep ms | H-Sweep FPS | AoS control ms | H-Sweep compiler stack frame |
|---|---:|---:|---:|---:|---:|
| 8 (retained) | 3,399,301 | 174.93 | 5.70 | 164.68 | 416 B |
| 16 | 2,437,045 | 173.98 | 5.70 | 164.68 | 544 B |
| 32 | 1,721,403 | 171.94 | 5.80 | 164.68 | 800 B |
| 64 | 1,443,019 | 234.50 | 4.30 | 170.12 | 1,312 B |

32 row tiles reduced the interval-average frame time only 1.7% while adding
384 B to the function stack; 64 row tiles were slower and changed placement.
This initial prototype therefore retained eight row tiles and no device history.
The later packet-start experiment below supersedes the device history decision. Final ESP8266 NoSDK links at 30,156 B IRAM,
11,968 B DRAM, 375,172 B IROM on V64dc. Comparing to the eight-tile benchmark
build, all IRAM and initialized DRAM bytes match and the only flash-section
byte differences are the four build-time strings. This is emulator evidence,
not physical board proof.

For reproduction, use the existing `tools/hsweep_bench.cpp` with
`-DHSWEEP_DEVICE_TILES=8/16/32/64` (normal native narrow pool flags), and
the same compile-time override in the NoSDK C++ compiler, then
`tools/espemu_renderer_bench.py --modes=3,4 --downs=5 --seg=7 --tp=26.5,21,14.5 --yaw=3142 --pitch=-300 --freeze`.
The test programs use disposable saves. Browser validation includes actual
WASM parity and a focused browser-enabled native sanitizer fixture exercising
two binary siblings at the same local key/revision, mining, ring remap,
unknown/known air/data, high camera Y and new worlds.


## Selected 64 shared packet-start history + host cache comparison

Kouzy requested a 64-entry shared packet-start history as the engine default
and three host-only controls per renderer. Maintain the existing 8 row tiles,
16 rays per packet; apply the same compact history to the first ray of every
packet (x=0,16,...,112) across rows and frames. All packets use a shared table,
rather than duplicating the same nearby slices in separate banks.

Instead of caching the absolute local coordinate, a resident proof uses the
physical pair index, binary half tag, and local Y. A hit always resolves the
current ring column and reads the live material; inline references uniquely
encode their exact occupancy. Known air, empty-Y and unresolved slices have
canonical exact proofs, rechecked from current metadata. A 64-entry four-way
table stores a 32-bit identity (including occupancy flags) and two 32-bit
row masks, 12 bytes/entry. A compact slot bitmap avoids scanning entries for
unrelated loads. The owning pair is invalidated at every allocation or
successful store/binary mutation, including both binary siblings, and the
whole history is cleared on pool reset. There is no per-slot revision table
on ESP8266. A ring remap can reuse the same unchanged physical record without
aliasing another sibling; no persisted pointer or cached material.

Device: +816 B static DRAM (64*12 B entries, 16 victim bytes, 32 B slot bitmap,
flags/alignment); the H-Sweep compiler stack frame stays 416 B. The selected
history uses current live scene metadata and has no new heap allocation.
Browser-only Plane edge proofs keep their existing slot revisions plus binary
half tag (the sibling-alias fix is retained).

### Render Lab comparison

The H-Sweep-only selector is **Off / 8-row / 64-shared** (default).
Off builds occupancy on every query; 8-row is the existing eight-entry
packet-shared scanline cache, with no persistent history; 64-shared applies
the device path. Plane SoA and AoS share a separate selector **Off / 16-row /
Shared** (default). Plane Off disables the last-column pointer cache,
voxel-material cache and saved empty-cube/row/edge proofs, but still computes
fresh hierarchy and steps through proven-empty cubes normally. 16-row
preserves only the existing packet/direction-group caches, not the shared
row or cross-frame edge history. Shared keeps the existing browser behavior.
The settings are host-only, saved in scene/preferences, and not EEPROM
or firmware menu options. Host research builds may override row/edge sizes,
associativity and banks with compiler flags below.

Same fixed reference WASM scene, all three H modes and both Plane modes
have identical textured pixels and hit distances. H boundary events are
identical; Plane Off differs in reported traversal step count on ten miss
rays, with identical hit-ray counts and distances. Actual
[host counters](benchmarks/host_cache_modes.csv):

| Renderer/cache | Fills or hierarchy visits | Packet-start fills (H only) |
|---|---:|---:|
| H Off | 230,991 | 13,277 |
| H 8-row | 25,115 | 8,835 |
| H 64-shared | 16,458 | 178 |
| Plane SoA/AoS Off | 357,020 | — |
| Plane SoA/AoS 16-row | 77,212 | — |
| Plane SoA/AoS Shared | 46,350 | — |

H shared hit rate 92.9%; packet-start fills down 98.0% from 8-row.
Canonical air/empty-Y/unknown reuse still validates current metadata; these
counts measure slice construction, not CPU cycles or ring lookup calls.
Native narrow benchmark over 576 frames/variant: 3,399,301 → 1,085,130 fills,
exact 24 aggregate hashes, 164,292,860 events and 5,168,234 material hits;
[raw counters](benchmarks/hsweep_shared64_native.csv).

### Device timing and cost

Actual NoSDK espemu 160/80 MHz frozen Riverlands scene, same 173 data,
130 empty, 21 unloaded, 196 pairs occupied, player 26.50,21.00,30.50.
Baseline 8-row and final compact 64-shared:
H-Sweep **174.93 → 180.32 ms**, 5.70 → 5.50 FPS (3.08% slower frame time).
AoS control 164.69 → 164.56 ms. Auto capacity 212 → 205 pairs, 16 → 9 free
pairs; gameplay heap 9,164 → 10,028 B, not equal allocated pool size (both
have the same actual frozen residency). IRAM 30,156 → 30,148 B, IROM
375,172 → 376,052 B, DRAM 11,968 → 12,784 B. Other renderers also pay
the static RAM reservation, even though they do not use this history.
[Variant CSV](benchmarks/hsweep_shared64_espemu.csv). One/two/four ways,
canonical empty shortcuts and inlining were compared; the selected four-way
outlined history with cheap canonical proofs and the original row builder
produced the best measured shared-cache time. It still trails the eight-row
baseline in this frozen scene: retain the requested 64 default for the
owner's review, not a claim of improved FPS. Physical timing untested.

### Host-only research overrides

The standard browser build matches the 8-row/64-shared device sizes.
For disposable alternative browser builds, flags
`HSWEEP_ROW_TILES`, `HSWEEP_EDGE_TILES`, `HSWEEP_EDGE_WAYS`,
`HSWEEP_EDGE_BANKS`, `HSWEEP_FIRST_COLUMN_ONLY` retain the experiments:
1024 row+1024 edge with first-column-only; 8 row+8 edge per packet
(`EDGE_BANKS=8`); 8 row+256 shared, etc. Sizes/sets must be powers of two,
and the browser selector labels describe the standard build. Firmware
ignores these flags. These alternatives do not modify the normal device
cache size.

All actual WASM mode switches, warm/cold rate, 12 diagnostic configurations,
mined cached slice, ring shifts, binary/inline changes and new-world parity
passed. Focused browser and narrow-device ASan/UBSan fixtures verify
slot writes, reuse, sibling remap, known air/unloaded, high-Y and reset;
H-Sweep 124-frame native pixel parity passed. Full host/UI suites passed
the initial compact candidate; final browser/NoSDK builds and focused
new-path tests passed. CI checks the complete final matrix.
