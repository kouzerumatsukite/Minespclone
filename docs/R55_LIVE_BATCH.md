# R55 opt-in live streaming batch prototype
2026-12-23 13:29 WITA (UTC+08:00), CutieDot.
Stacked on research PR #172, exact commit db5b9f85112dd326a21446b4ae1ab68b83a4fc99.

## Integration and safety
The actual streamer finds its best and second-best existing requests using the same ranking/pass order, and only batches two keys from the same physical R55 bank. No new speculative request is introduced. Both decoded results are provisional until the whole read succeeds; a failure drops them and invokes the ordinary single-read path. The second request is consumed only if it wins the next scheduler pass, otherwise discarded. The buffers are scoped to the tick, discarded before retry/eviction and never retained across ring shifts or edits. The batch reader never writes files. The existing single-read path retains its existing recovery behavior.

The experiment requires compile flag MINESPCLONE_R55_LIVE_BATCH and an explicit in-test runtime enable; normal builds and defaults are unchanged. It requires unlimited stream budget (0 ms), synchronous loading, filesystem ready, at least four spare physical pairs above the edit reserve, and free heap at least the soft floor plus 552 B staging plus 1 KiB headroom. The ordinary 15 ms budget remains unchanged because a second speculative read could exceed it. No batching across scheduling-yield boundaries; no async worker, low-heap or emergency-eviction changes. Production Arduino IRAM, concurrency/reentrancy, stack high-water, default-budget behavior and normal camera movement are not yet established. Existing per-load diagnostics exclude prefetched storage time; separate experimental counters record actual batch reads and consumption. The test-only binary must not be used on personal saves.

## Actual ESP8266 NoSDK / ESPemu
Pinned same emulator and toolchain as [the isolated storage experiment](R55_BATCH_READ.md). CPU 160 MHz, flash 80 MHz, cold cache at each run, warming naturally during streaming, flash latency explicitly off/on. Fixed 5x5 window, 60 physical 240 B pool pairs, two dirty index entries, nearest ordering. Each world contains a 32-edit overlay plus a mixture of saved data, explicit air and absent records in one bank, with generated terrain elsewhere. Heights 32 and 128. For each height and latency mode, two alternated A/B runs of 20 real streaming ticks at four loads/tick; render Y-Sweep after each tick. This measures streaming and rendering, not complete interactive frame/input timing. Each pair compares resident state, all resident voxel content hashes and free pool slots at every tick. 160 paired frames (320 observations), all matched.

| Latency | Height | Streaming median ms | Streaming p95 ms | Stream + render median ms | Stream + render p95 ms |
|---|---:|---:|---:|---:|---:|
| off | 32 | 47.861 → 30.979 | 76.463 → 58.711 | 98.477 → 81.748 | 127.212 → 109.464 |
| off | 128 | 51.363 → 45.100 | 76.636 → 68.713 | 121.459 → 115.551 | 147.082 → 139.152 |
| on | 32 | 75.948 → 46.889 | 128.687 → 92.956 | 126.706 → 97.513 | 179.440 → 143.706 |
| on | 128 | 80.284 → 63.108 | 117.390 → 105.060 | 150.376 → 133.553 | 187.142 → 175.503 |

Per 40 batch-on ticks, 68 and 44 batches respectively (136 and 88 records consumed, no discards/fallbacks). Peak heap sampled at real malloc/calloc/realloc/free boundaries: 45,612 → 45,052 B free for 32, 44,868 → 44,308 B for 128, a 560 B extra peak heap cost (552 B payload + allocator overhead). No permanent buffers. 24 B experimental counters and enable flag are compile-gated. IRAM 29,036/32,768 B, DRAM 12,824/81,920 B for the disposable probe, not a production-size comparison. No physical board FPS claimed.

Host ASan+UBSan test (LSan disabled in sandbox): nearest and view-order tick parity, unchanged saved bytes, finite-budget/one-step/low-heap gates, fault hook bypass, transient read/open/seek failure, and edit-save-unload-reload across ring shift in legacy and tall worlds. Host file opens 63→50 (32) and 59→50 (128). Default native test passed. The earlier test still handles source parity and injected persistent/short-read faults. Remaining: low-heap allocation failure on actual device, broader moving-camera routes, and bounded 15-ms budget integration; no recommendation to enable yet.

Raw [paired emulator results](benchmarks/r55-live-batch-espemu.csv).

## Checkpoint cadence: 256 B versus 4 KiB (model, not implemented)
Using 4,096 actual encoded R55 append records, 274,107 log bytes, 66.92 B/record, a *hypothetical* 272 B checkpoint (64 x 4 B offsets + 16 B illustrative header) after complete records cross the byte threshold:

| Threshold | Checkpoints | Extra logical bytes | Extra logical write volume | Largest complete uncovered tail |
|---|---:|---:|---:|---:|
| 256 B | 910 | 247,520 | 90.30% | 239 B |
| 4,096 B | 66 | 17,952 | 6.55% | 4,089 B |

4 KiB is the first candidate. These are logical bytes, not actual LittleFS page programs/erases or measured latency. Short/failed checkpoint writes can leave a larger tail; the original log remains authoritative. An optional sidecar must bind the exact log generation and committed prefix. R55 currently has no persistent log epoch: validating just path, size or a final record cannot safely recognize a reused/truncated log, especially across legacy firmware compaction. Do not trust a sidecar until that identity problem is solved and fault injection proves it; a stale/missing/malformed checkpoint falls back to scanning the original log. A read failure is not proof of a torn record; never truncate acknowledged data based on one. Keep ordinary edit durability unchanged. Include legacy firmware compatibility, power cuts during checkpoint publication/compaction, stale sidecars and nonmutating read errors in the next evaluation.

## Reproduction
```sh
g++ -std=gnu++17 -O1 -g -fsanitize=address,undefined -I. tests/cpp/r55_live_batch_test.cpp -o /tmp/r55-live -lm
ASAN_OPTIONS=detect_leaks=0 /tmp/r55-live
g++ -std=gnu++17 -O1 -I. tests/cpp/r55_checkpoint_cadence_test.cpp -o /tmp/r55-checkpoint -lm
/tmp/r55-checkpoint
OUT_DIR=/tmp/r55-live-firmware bash tools/r55_live_probe_build.sh
python3 tools/r55_live_probe_run.py /path/to/esp8266emu /tmp/r55-live-firmware/app.bin /tmp/r55-live-runs
```

## Kouzy's next idea: proven-air regions (design only)
Y-Sweep presently rejects horizontal blocks at 8×8, 4×4 and 2×2, with a vertical occupancy mask and explicit unknown/Fog handling. A 32×32 horizontal region tier could combine four vertical 32-block banks in tall worlds. A jump is safe only where every traversed ray interval intersects proven-empty height bands; unknown, out-of-window, invalid metadata and unverified stored overrides must conservatively stop the larger jump. Preserve first-unknown demand/residency accounting, global region alignment (including negative coordinates and partially resident edge regions), and tie/boundary math. Compare exact framebuffer and diagnostic parity while editing, shifting, switching Air/Fog, and rendering tall worlds.

Storage already creates regions only on dirty saves, not ordinary procedural loads. Untouched generated-air regions need no file. If generated solid terrain is mined completely away, a saved explicit-air override is necessary; absence is not synonymous with saved air. For fast loads, test an ephemeral per-bank proof (64 verified explicit-air records, or a combination of verified records and generator-proven absent air). First access must validate the current snapshot/dirty generation; cache absence is not a proof of emptiness. A valid proof can resolve a batch of empty residents without reopening files, allocating slots, or regenerating terrain; invalidate on every edit, compaction, recovery and cache eviction, and fall back on any ambiguous read. An all-air region summary on flash has the same generation/compatibility hazards as a checkpoint and is not part of this prototype.
