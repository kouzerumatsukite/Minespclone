# Live exact inline slabs

CutieDot / #133, 2026-12-22 12:15 WITA (UTC+08:00). Base: V64cw / `4925bbb85a0bf64ab8c8b42cbfb04ef5abc56540`.

## Format and controls

Enabled by default since V64dl; commands `/set chunks binary true` and `/set chunks inline true` enable each tier. Save & exit and Continue (or a scratch new world) to reload residents using the policy. Disabling inline stops new inline loads/demotions, but existing inline residents remain readable and editable until unloaded. The benchmark below used opt-in builds before the defaults changed.

Tag 11 means the reference is a material/height byte, not a pool address. Height 1–8, same non-air ID for every voxel below that height in all 64 columns, air above. No holes, mixed solids, unequal column heights, overhangs, or approximation. `0xFF` is valid at codec level (ID 31, height 8), but the current R55 raw domain remains 0–15. All-air is known-empty. Packed, binary and extended formats remain available.

Existing metadata stays 7 B per column on narrow and 12 B on wide targets, no new per-column allocation or save format. Each inline record costs **0 B pool**, compared with 120 B for binary. Physics and renderers use direct material and occupancy masks. The browser Plane edge history distinguishes content-based slab proofs from pool revision IDs; pool ownership, reference tracking, and eviction rankings never interpret inline references as slot indices. Inline slabs are not pool-pressure victims because they cannot free a pair; ring shifts still unload and flush them normally. With inline enabled, a candidate is attempted before emergency eviction, so free inline or known-empty records can load at the reserve floor; genuine failed pool requests follow the existing fallback and four-pair reserve. Failed edit promotion keeps the old record and dirty state.

Inspector cell bit 10 is inline (cyan); status gives count and separate whole-pair/unit usage. The inspector shows zero occupied pool bytes for inline contents.

## Native host walk/turn

150 frames per route, first 25 excluded, two seeds (1 and 42), 4 loads/frame, AoS16. Same exact pool+window RAM and guard configuration between binary-only and binary+inline. Pool+window budget: 9×9, 75 pairs, 19,267 B (1,267 B window); 12×12, 210 pairs, 52,650 B (2,250 B window). Does not include device stack, flash I/O or total heap. Values below average the two seed runs. p95 is average of each run's p95 frame time including streaming and rendering; host timings are noisy and are not ESP8266 predictions.

| Width | Preset | Data residents, binary → inline | Inline residents | Free pairs, binary → inline | p95 ms, binary → inline |
| --- | --- | ---: | ---: | ---: | ---: |
| 9 | Plains | 70.61 → 73.19 | 3.52 | 4.46 → 4.51 | 0.207 → 0.243 |
| 9 | Hills | 65.78 → 65.88 | 0.00 | 4.23 → 4.24 | 0.251 → 0.244 |
| 9 | Mountains | 72.83 → 79.28 | 8.59 | 4.04 → 4.06 | 0.217 → 0.244 |
| 9 | Superflat | 46.07 → 46.07 | 0.00 | 5.35 → 5.35 | 0.032 → 0.038 |
| 9 | Riverlands | 67.78 → 67.83 | 0.00 | 4.33 → 4.29 | 0.370 → 0.285 |
| 9 | Desert | 82.53 → 83.40 | 2.34 | 5.34 → 5.40 | 0.169 → 0.124 |
| 9 | Snowlands | 68.16 → 68.12 | 0.00 | 5.03 → 5.02 | 0.167 → 0.133 |
| 9 | Ocean | 89.95 → 129.88 | 65.82 | 5.33 → 8.29 | 0.103 → 0.044 |
| 9 | Mixed | 84.50 → 111.94 | 44.69 | 4.98 → 7.13 | 0.411 → 0.430 |
| 12 | Plains | 180.97 → 182.38 | 4.25 | 30.03 → 30.94 | 0.194 → 0.192 |
| 12 | Hills | 167.67 → 167.68 | 0.00 | 28.52 → 28.52 | 0.222 → 0.217 |
| 12 | Mountains | 198.11 → 205.59 | 10.31 | 17.84 → 18.69 | 0.259 → 0.292 |
| 12 | Superflat | 111.35 → 111.35 | 0.00 | 42.71 → 42.71 | 0.044 → 0.044 |
| 12 | Riverlands | 175.37 → 175.38 | 0.00 | 26.82 → 26.80 | 0.298 → 0.269 |
| 12 | Desert | 180.38 → 180.93 | 3.75 | 56.68 → 58.05 | 0.102 → 0.070 |
| 12 | Snowlands | 159.43 → 159.44 | 0.00 | 41.05 → 41.04 | 0.110 → 0.075 |
| 12 | Ocean | 217.68 → 221.76 | 110.56 | 39.61 → 91.70 | 0.074 → 0.046 |
| 12 | Mixed | 211.32 → 217.08 | 77.10 | 33.38 → 66.70 | 0.252 → 0.152 |

Ocean and Mixed account for most of the benefit; the Riverlands route sees no inline residents and little change. None of these runs proves a change in visible distance. This differs from the fixed-trace survey: live policy, same RAM, different route, actual allocations and streaming feedback.

Reproduce from repository root: `g++ -std=gnu++17 -O2 -I. tools/live_inline_bench.cpp -o /tmp/live-inline-bench -lm` then run the executable **from a fresh scratch directory** (it removes local saves). Per-seed counts and worst frame time are printed.

## NoSDK compile and espemu

GCC Xtensa LX106 12.2, picolibc 1.8, 160 MHz CPU/80 MHz flash, IRAM tier 3.

| Section | V64cw | Inline |
| --- | ---: | ---: |
| IRAM | 29,948 B | 30,236 B (+288) |
| DRAM data+bss | 11,968 B | 11,968 B |
| IROM | 370,524 B | 371,644 B (+1,120) |

Actual firmware in headless espemu (test-only initial feature flags; committed defaults are off). 9×9 Riverlands, 212 pairs, same camera and script. End snapshot: both 204 data residents, 102 known air, 9 free whole pairs, 406/424 units, 9,164 B free heap. Inline count 0. Three to four UART FPS observations per renderer, active streaming; not an isolated lookup measurement.

| Renderer | Binary only fps | Binary + inline fps |
| --- | ---: | ---: |
| HDDA | 6.63 | 6.22 |
| Y-Sweep | 19.60 | 18.90 |
| Plane SoA | 5.10 | 5.00 |
| Plane AoS | 5.93 | 5.80 |

An implementation cost is visible in this no-benefit scene. A second real firmware run changed only the New World preset to Ocean (three Right presses on Preset) and camera Y to 17. Both ended with 162 data + 162 known air, zero unloaded, and 9,164 B free heap. Inline had 81 data slabs without pool allocation: **287 → 206 occupied units (−9,720 B), 68 → 109 whole free pairs**. The preallocated pool is unchanged, so this frees capacity within the pool, not general heap.

| Renderer | Ocean binary only fps | Ocean binary + inline fps |
| --- | ---: | ---: |
| HDDA | 6.80 | 6.87 |
| Y-Sweep | 16.00 | 16.00 |
| Plane SoA | 6.63 | 6.63 |
| Plane AoS | 7.47 | 7.47 |

Same espemu script route, three UART samples each. Reproduce with the base and candidate built with binary enabled initially, candidate inline enabled initially (test builds only), and `tools/espemu_renderer_bench.py --downs=5 --seg=6 --tp=26.5,21,14.5 --yaw=3142 --pitch=-300` with the appropriate output directory and emulator; for Ocean, select Ocean in the New World menu and use Y=17. This is a capacity improvement on slab-rich terrain, not proven viewing-distance improvement or hardware performance. Keep off by default. Physical board not tested.

## Validation

- Native exact slab codec, all heights/all voxels, rejection of holes/mixed/unequal columns, zero allocator units, narrow and wide reference layouts, promotion/demotion, reserve, full-pool failed edit, dirty inline save/reload and failure, known-empty and ownership audit. All four renderer framebuffer checks, real physics collision; ASan/UBSan in both index widths (collision added after the sanitizer run; separately checked natively).
- Real Render Lab WASM: custom R55 fixture, inspector masks and accounting, all four renderer/warm cache parity, existing binary/compact/extended RAM tests and inspector tests. Cross-version comparison to V64cw: 9,408 exact chunks, saved-world parity, 516,096 unchanged normal pixels and 342 diagnostic frames. Both v60 parity checks and visit RGB test pass.
- NoSDK firmware compile and espemu runs above; no physical hardware validation.
