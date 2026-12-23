# #137 — bounded live visibility restoration

CutieDot, 2026-12-22 13:31 WITA (UTC+08:00). **Stacked on draft #136** (`ce33b1fff8cdfea795ad5c4018d58a2fba4c00c7`); review that host experiment first. This is a build-gated prototype, **not enabled in normal firmware or WASM**. No save-format change, no user-facing settings change, no merge requested.

## Runtime experiment

Compile with `MINESPCLONE_VISIBILITY_LIVE=1` in the prototype harness. Its two activation flags default false: request metadata before allocating a world; enable only after authoritative world initialization. The stock build neither allocates the table nor executes the hooks. The experimental build refuses unguarded console teleport / remote camera restore; inspector reports an approximate flag and refuses to return substitute voxel arrays. This is not yet a supported end-user toggle.

- Classify only new, reconstructible, clean far records during the actual loading/commit path. Continue to use the existing inline and binary codecs. Keep a 3×3 horizontal protected ring exact, preserve air/solid occupancy, bedrock, glass and water. Unknown interior is treated as **open in both Air and Fog**, because gameplay rays may otherwise expose hidden faces. Close outward horizontal window faces only for an inside camera; top and bottom are open.
- One byte per allocated subchunk entry: approximation bit plus six modified-face bits. A buried interior-only record does not need restoration on an unrelated edge or neighbour change. Reconstruct by reading exact R55 overlay/base first; regenerate only on confirmed absence. If the read/decode fails, or the source differs in protected ID/occupancy, block the transition. Never save a substitute.
- One 16-entry deduplicated queue, absolute subchunk key + reason bits, event-specific bounded cursor; a request is serviced only on retry of the same event. Reversal/event change cancels that reason, and unload/reuse removes its key. No full-window source oracle or reconstruction scan. Approach checks just the newly entered ring strips, boundary shifts check only the former far edge; eviction/edits check the adjacent modified faces. Newly loaded neighbors cannot expose a face that was conservatively open.
- At most 96 metadata checks, 1 / 2 / 4 cold restoration attempts, and **four total work units** per configured frame (restoration or load acquisition attempts; on pressure one existing eviction search may consume a unit). This is a bounded count, not a hard wall-clock deadline: one source read/generation can overrun the time allowance, recorded separately. Retried failed reads/allocations count against the limit; a queue entry is attempted at most once per frame.
- Defer movement into an unresolved near ring, edge shifts, eviction, edit or material selection until restoration passes. Diagonal shifts are individually guarded X then Z; a blocked X does not cancel itself by attempting Z. A blocked interaction is withheld rather than returning invented material and must be retried. Interaction is handled before ordinary loads; approach/exposure guard work shares its same budget. Streaming-related restore misses may use an ordinary existing far-eviction search for pressure relief; this is not a separate full-window visibility scan. Visibility-deferred eviction is not misclassified as a dirty-save failure.
- Four whole edit pairs remain available to streaming (explicit edits retain existing permission to spend the reserve). Dirty records are exact; save explicitly refuses an approximate dirty record. A failed promotion retains old content, ownership and flags. Classification is skipped while a transition is pending to prevent a new substitution in an already-scanned area.

Limitations: only initial admission is a demotion opportunity; no resident-neighbour-triggered reclassification yet. Unknown Fog closure is deliberately not exploited, so residency gains may be lower than the complete-neighbour snapshot model. The next candidate optimization is a bounded resident-demotion opportunity queue, **not** increasing the restoration limit. No physical-board verification. Inspector refuses a substitute rather than initiating an unbounded restore on click. The prototype is single-thread streaming; parallel generation-job integration and a supported runtime toggle are deferred.

## Focused real-pool tests

`tests/cpp/bounded_visibility_restore_test.cpp` uses actual engine pool, R55 read/write, real shifts, and source fault injection. Five far former-edge slabs must restore; a sixth interior-only slab stays compressed. After shift, dig two layers through the exact slab and verify all 512 saved voxels. Also exercise a reversal, diagonal axis commits, near-ring arrival, Fog toggle, actually exposed eviction, blocked read, dirty save refusal/retry, queue dedup/capacity and full-pool retry.

| Restore-attempt limit | Frames to commit shift | Restores | Peak queue | Longest successful wait (frames) | Peak metadata checks |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 5 | 5 | 5 | 4 | 48 |
| 2 | 3 | 5 | 5 | 2 | 48 |
| 4 | 2 | 5 | 5 | 1 | 48 |

All five restore exactly; unaffected sixth remains a zero-byte approximation. Native checks and narrow/wide ASan/UBSan passed (the final two-layer post-shift dig, near approach and dedup additions also passed the native check).

## Native **live** streaming replay

`tools/live_restore_bench.cpp` runs the actual physics, stream and four-unit acquisition budget (including retries in the exact control), AoS16 render, and real paired pool. Widths 12 and 17, three presets (Plains, Mountains, Riverlands), seeds 1/42, four modes, 240 frames each; first 60 stationary frames excluded from mean/performance sampling. Walk +X, diagonal, reverse and stop; same input path, but deferred moves cause positions to differ (movement distance reported). No full-world cache exists in runtime. After the timed tick, the host-only oracle from #136 validates every approximate record against exact source, actual known neighbours and player proximity; zero certificate mismatches over 8,640 experimental frames, zero dirty approximate records or stream reserve violations. The separate #136 framebuffer comparison established same-mask parity; this live test validates the exposure invariant, not identical frames along different-occupancy routes.

Total modeled allocation budget 52,650 B at both widths. Exact window metadata 2,250 B / 4,517 B, experimental 2,826 B / 5,673 B. Charge 1,196 B extra fixed queue/cursor/counter and conservative scratch allowance (not a device stack measurement). Round down to whole pairs: 12×12 exact 210 / prototype 202; 17×17 exact 200 / prototype 190. Four reserved edit pairs in all runs.

The independent sampled visibility oracle reports rays with an actual terrain hit before missing resident data versus real terrain behind unknown. Ray visibility is a 192-direction geometric sample, not pixel counts. Peak and average restoration counters cover all 240 ticks; timing and resident means exclude warmup.

| Width | Cap | Avg resident data | Approx / inline | Visible rays | Blocked terrain rays | Movement (blocks) | avg p95 ms | worst ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 12 | Exact | 196.52 | 0.00 / 0.00 | 154.26 | 0.33 | 123.20 | 3.40 | 6.18 |
| 12 | 1 | 190.90 | 2.00 / 0.22 | 153.53 | 0.60 | 121.59 | 3.41 | 7.64 |
| 12 | 2 | 190.67 | 2.01 / 0.21 | 153.63 | 0.56 | 121.44 | 3.20 | 56.08 |
| 12 | 4 | 190.67 | 2.01 / 0.21 | 153.63 | 0.56 | 121.44 | 2.87 | 8.97 |
| 17 | Exact | 190.23 | 0.00 / 0.00 | 164.14 | 1.31 | 123.20 | 3.31 | 12.74 |
| 17 | 1 | 182.28 | 1.98 / 0.00 | 162.80 | 1.53 | 119.97 | 3.21 | 6.50 |
| 17 | 2 | 182.12 | 1.98 / 0.00 | 163.14 | 1.52 | 119.83 | 3.45 | 10.68 |
| 17 | 4 | 182.12 | 1.98 / 0.00 | 163.14 | 1.52 | 119.83 | 3.66 | 7.33 |

| Width | Cap | Checks/frame mean / peak | Cold attempts/frame mean / peak | Restores/route mean | Allocation refusals/route mean | Peak queue | Max successful wait frames |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 12 | 1 | 4.88 / 72 | 0.069 / 1 | 4.00 | 12.50 | 3 | 4 |
| 12 | 2 | 5.03 / 72 | 0.069 / 2 | 4.67 | 12.00 | 3 | 3 |
| 12 | 4 | 5.03 / 72 | 0.071 / 3 | 4.67 | 12.33 | 3 | 3 |
| 17 | 1 | 6.68 / 92 | 0.099 / 1 | 1.67 | 22.17 | 2 | 3 |
| 17 | 2 | 6.67 / 92 | 0.114 / 2 | 1.67 | 25.67 | 2 | 3 |
| 17 | 4 | 6.67 / 92 | 0.114 / 2 | 1.67 | 25.67 | 2 | 3 |

All actual work peaks <=4, restores <= cap, checks <=96. One live 12×12/two-cap run recorded an overrun including a 56 ms worst host frame; the remaining runs had none. A count cap cannot guarantee a fixed elapsed deadline. The bulk of refusals are pool pressure, not source errors; zero read failures in normal routes (faults tested separately). Full per-seed rows include actual retries, cancelled requests and pressure evictions: [live_restore137.csv](benchmarks/live_restore137.csv).

**Negative result:** the real live path does not reproduce the generous #136 snapshot savings. Conservative unknown-open, admission-only classification has ~2 substituted residents on average; metadata/queue/scratch consume 8 or 10 pairs at the given budget, so resident data decreases by ~3–4%, with no viewing-distance gain. At realistic demand the 1/2/4 caps are nearly indistinguishable except stress bursts. Keep off; two is a reasonable future experimental starting cap only after better demotion eligibility. Avoid repeated futile cold reads at the four-pair floor in the next prototype.

## NoSDK compile and actual espemu smoke

Local Debian GCC Xtensa LX106 12.2, picolibc 1.8, 160 MHz CPU / 80 MHz flash, tier 3. Two test-only images, exact binary+inline enabled in both; experimental image requested metadata and activated visibility after successful new world initialization. No production defaults or activation changes committed.

| Section | Exact compile | Experimental compile |
| --- | ---: | ---: |
| IRAM | 30,236 B | 30,236 B |
| DRAM data+bss | 11,968 B | 12,480 B (+512) |
| IROM | 371,652 B | 380,740 B (+9,088) |

Actual NoSDK hardware-model emulator, default 9×9 Riverlands, automatically allocated 212 / 206 pairs (not equal-RAM controlled). Same 17-second serial forward and reversal input, 4 renderer segments; no teleport, 3 observations per renderer. End control 187 data, 18 free pairs, 9,164 B free heap; experiment 184 data, 15 free pairs, 9,764 B free heap, 2 approximate residents; **308 checks, 3 real cold restores, 0 blocked transitions, empty queue, peak 4 work units**. Final camera position differs slightly.

| Renderer | Exact FPS | Experimental FPS |
| --- | ---: | ---: |
| HDDA | 5.57 | 5.50 |
| Y-Sweep | 24.27 | 23.90 |
| Plane SoA | 8.67 | 8.70 |
| Plane AoS | 14.80 | 14.70 |

This is a live firmware smoke test, not a calibrated performance or equal-allocation comparison, and not physical hardware.

## Reproduction

From repository root (always run from a **disposable** scratch directory; tests remove local saves):
```sh
g++ -std=gnu++17 -O1 -I. tests/cpp/bounded_visibility_restore_test.cpp -o /tmp/restore-check -lm
g++ -std=gnu++17 -O2 -I. tools/live_restore_bench.cpp -o /tmp/live-restore -lm
mkdir -p /tmp/restore-run
cd /tmp/restore-run
/tmp/restore-check
/tmp/live-restore >engine.log 2>results.csv
```
Add `-DENGINE_SMALL_POOL -fsanitize=address,undefined` for narrow sanitized checks. For an experimental NoSDK build, use a **scratch copy** with `-DMINESPCLONE_VISIBILITY_LIVE=1`, request metadata before startup and activate only after successful new-world initialization; compare against a normal exact binary+inline build. Keep actual installed builds unchanged. No physical-board result.
