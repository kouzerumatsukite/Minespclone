# Plane ring-column cache survey

2026-12-22 17:28 WITA (UTC+08:00). Baseline V64db, commit
`739c68bef25a50eb2796a6bc62eb2e307aa38a2c`.
Following the H-Sweep slice-cache work, test whether a larger XZ ring-column
pointer cache benefits Plane SoA and AoS. **Keep the existing renderer: none
of the alternatives provides a meaningful measured speedup.** No firmware,
WASM, renderer defaults, allocation layout or save format changes in this PR.

## Why H-Sweep and Plane differ

Both resolve the same ring window via `getRingColumn(cx,cz)`. Plane already
caches the last physical XZ column across all lanes and planes in a direction
group, one proven empty cube, and eight voxel-material entries. The additional
proof/material carry across packets and revision-checked first-column history
are browser-only. H-Sweep's new 8-entry cache holds an entire exact 8x8 occupancy
slice at a given Y, not just a column pointer, and saves repeated mask gathering
and hierarchy tests as well as ring lookups.

Experimental cache keys use physical local chunk X/Z, not major/minor axis order.
Reset them each screen row, carry across packets and groups, and compare the
complete packed key on a hit. The direct 1/2/4/8 variants use a direct-mapped
array indexed by (cx + 3*cz) & (N-1) plus the most recent pointer as a fast path.
Other variants inline the cache method, explicitly keep the renderer out of line,
use a single packed key, use two MRU entries, or replace the generic wrapping
loops with one conditional subtract per axis (valid for in-window coordinates).
Only the pointer is cached: residency touches, voxel reads, occupancy proof,
first-unknown notifications and ray-step accounting are unchanged.

## Native traversal counts

Actual rendering with counters (not timing): Plane SoA and AoS, 16 lanes;
9/12-column windows, three presets, seeds 1/42, binary+inline off/on, 12 views
with Air/Fog. 48 batches of 24 frames per variant, 1,152 frames per variant.
All ten variants (11,520 renders) matched the same 48 aggregate framebuffer
hashes, 132,450,798 traversal visits, 227,899,726 iterative boundary events
and 10,336,192 material hits. The number of pointer lookup requests was unchanged
at 16,398,858. [Per-batch CSV](benchmarks/plane_ring_native.csv).

| Strategy | Actual column resolutions | Reduction |
|---|---:|---:|
| Existing single, group-local | 5,704,808 | reference |
| Direct 1, row-local | 5,418,840 | 5.0% |
| Direct 2, row-local | 2,845,411 | 50.1% |
| Direct 4, row-local | 2,417,935 | 57.6% |
| Direct 8, row-local | 1,571,985 | 72.4% |
| Two MRU, bounded wrap | 2,979,386 | 47.8% |

The inlined direct8 variants have the same resolutions as direct8. Single-key
inline uses the same resolution count as direct1; fast-wrap baseline retains
the original count. These counts exclude the browser-only first-column
revision helper and are measured with the firmware-style native path.

## ESP8266 NoSDK, actual espemu firmware

GCC 12.2, 160 MHz CPU / 80 MHz flash, TFT. Frozen Riverlands, 9x9 window,
212 pairs, 173 data subchunks, 130 air, 21 unloaded, 392/424 occupied 120 B units,
16 free whole pairs, binary/inline off, 9,164 B gameplay heap. Final player
26.50,21.00,30.50 in window coordinates; same camera and freeze state. SoA then
AoS with the same benchmark order in every build. Four/five interval samples per
renderer, reported average frame ms; not hardware timing or frame-tail estimates.
All final 128x112 gameplay viewport pixels matched; only the FPS HUD differed.
[Per-variant CSV including profile and stack sizes](benchmarks/plane_ring_espemu.csv).

| Strategy | SoA ms | AoS ms |
|---|---:|---:|
| Existing baseline | **183.03** | **129.41** |
| Direct 1 | 184.93 | 130.85 |
| Direct 2 | 184.51 | 130.35 |
| Direct 4 | 184.54 | 130.32 |
| Direct 8 | 184.74 | 130.38 |
| Direct 8, inline lookup | 183.50 | 128.98 |
| Direct 8, inline lookup + outlined renderer | 183.56 | 129.49 |
| Baseline with bounded wrapping | 184.27 | 129.73 |
| Single packed key + inline bounded wrapping | 183.17 | 129.63 |
| Two MRU + inline bounded wrapping | 182.42 | 129.06 |

The two-MRU variant improves both modes by just 0.33% and 0.27%; the
direct8 inline AoS alone gains 0.33% while SoA regresses 0.26%. Do not
treat gains this small in one emulator scene as an adoption case. The ordinary
direct8 variant costs ~0.9% extra SoA time and ~0.75% extra AoS time, despite
the much larger reduction in native resolution count.

### Profile interpretation and memory

| Baseline profiler hit share | SoA | AoS |
|---|---:|---:|
| getRingColumn | 0.35% | 0.34% |
| cubeExit8 + cubeCount8 | 9.49% | 9.83% |
| sweepDelta | 5.30% | 7.76% |
| hddaChunkEmptySize | 2.41% | 2.59% |

The extra outlined cache lookup itself consumes 0.88% / 0.91% of profiler hits
in direct8; the original ring function is reduced to 0.10% / 0.05%. This
explains the diminishing returns. Inlining moves work into the parent function,
so those percentages no longer isolate cache cost. The next more promising
target is the cube-exit event count and boundary arithmetic, or the reciprocal
initialization, while keeping exact event counts and all renderer outputs.

All builds link, DRAM 11,968 B, unchanged gameplay heap and 6,144 B stack reserve.
The direct8 array plus last entry needs 72 B of local storage on LX106
(compiler can eliminate/rearrange it). Baseline SoA/AoS function frames are
576/512 B; outlined direct8-inline variants have 624/576 B. In the other
direct8 builds GCC inlines AoS into engineRenderViewport, dropping IRAM by
roughly 3.8 KB but adding flash code; this is placement, not a free RAM gain.
Two-MRU uses 576/528 B compiler frames and adds 192 B IRAM and 344 B IROM.
Compiler stack-frame estimates are not runtime watermarks. Physical board
timing and broader real-game frame-tail improvements remain unverified.

## Reproduction

The [research patch](benchmarks/plane_ring_survey.diff) is not applied in
production. Apply it only to a disposable checkout of the pinned baseline:
`git apply --unidiff-zero /path/to/plane_ring_survey.diff`. It adds the
counter harness, and flags listed below. Native runs delete local saves;
always use a fresh disposable run directory.

```sh
g++ -std=gnu++17 -O2 -DENGINE_SMALL_POOL -DPLANE_RING_COUNT=8 \
  -I. tools/plane_ring_bench.cpp -o /tmp/plane_ring_bench
mkdir -p /tmp/plane-ring-repro
(cd /tmp/plane-ring-repro && /tmp/plane_ring_bench >bench.log 2>counts.csv)
```

Use the same compile flags for the normal NoSDK build (pass them through a
wrapper for XTENSA_CXX, without PLANE_RING_PROFILE). Variant flags:

- Baseline: PLANE_RING_COUNT=0
- Direct 1/2/4/8: PLANE_RING_COUNT=1/2/4/8
- Direct 8 inline: PLANE_RING_COUNT=8, PLANE_RING_INLINE=1
- Direct 8 inline + outlined renderer: additionally PLANE_RING_NOINLINE=1
- Bounded wrap baseline: PLANE_RING_COUNT=0, PLANE_RING_FAST_WRAP=1
- Single key: PLANE_RING_COUNT=1, PLANE_RING_INLINE=1, PLANE_RING_SINGLE=1, PLANE_RING_FAST_WRAP=1
- Two MRU: PLANE_RING_COUNT=1, PLANE_RING_INLINE=1, PLANE_RING_MRU=1, PLANE_RING_FAST_WRAP=1

Build the usual NoSDK 160/80 firmware and package each ELF into app.bin with
nm.txt, using the same method for all variants. Then run:

```sh
python3 tools/espemu_renderer_bench.py OUTDIR --emu=/path/to/esp8266emu \
 --downs=5 --seg=7 --tp=26.5,21,14.5 --yaw=3142 --pitch=-300 --modes=2,3 --freeze
```

No cache candidate selected; preserve the existing faster/smaller runtime.
