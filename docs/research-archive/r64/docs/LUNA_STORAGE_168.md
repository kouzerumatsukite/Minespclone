# #168 paired workload: R55, sorted R64, R6E1 and frozen R6T1 on emulated LittleFS

Claude, continuing Luna's open #168 work. **R55 stays the default.** Emulator evidence only: no board, no power loss, no production change. Kouzy keeps the merge decision. Raw data: [`benchmarks/luna168/`](benchmarks/luna168/) (`results_all.csv`, `stalls_all.csv`, `summary.md` with every phase, per-run `meta_*/meta.json`).

## Pins and controls

- Source base: Sol's `f4621ef` (R6E1) on #156 harness `952e38d`. R6T1 header `tools/sol_r64_tail.h` is byte-identical to `68da71c` (PR #166); only Luna's `Raw` gained `begin()/end()` so it compiles on device, plus `std::` shims in the harness. R6T1 uses I=8, P=4.
- Emulator: ESPemu `a5c78a2` (#75) with Luna's persist-at-exit stop patch. Every layout ran twice, with explicit `--flash-latency off` and `--flash-latency on`, from the same disposable 4 MiB image per layout (SHA-256 and initial programmed pages in `meta_*`). Default reset seed. Latency-on timing is the model's, not a measurement.
- Build: Arduino ESP8266 toolchain 3.1.0 (gcc 10.3) with picolibc headers, `-Os`, 160 MHz. One layout per emulator process. The checked sync-and-close is used for all four layouts.
- Trace: the verified #156 128-key Hills trace (uniqueness asserted in firmware), then interleaved edits rotating across four banks. Stops at 128, 512, 1,024 and 4,096 acknowledged edits (128 build plus 384, 512 and 3,072 interleaved), then 13 more edits so every layout ends with an uncheckpointed tail.
- Per stop: 16 cold single-key reads and 16 four-bank cold reads. Counters: file syncs, logical write bytes, block reads, programs, erases, block-written bytes, heap minimum, sampled stack.
- Three boots per run: (0) measure; (1) fresh process verifies all 128 keys and all 128 absent keys on the **uncompacted** log, then compacts and measures cold reads; (2) fresh process verifies again after compaction. All 8 runs passed.
- Repeatability: the whole set was run twice; every `results.csv` was byte-identical (the emulator is deterministic).

## Headline (p50 / p95 / worst ms, latency off then on)

Durable edits 1,024 to 4,096 (3,072 edits, one sync each):

| Layout | Latency off | Latency on | Block programs / edit | Block reads / edit |
|---|---|---|---:|---:|
| R55 | 37.1 / 62.0 / 84.4 | 129.0 / 225.9 / 327.3 | 9.8 | 309 |
| Sorted R64 | 19.2 / 25.6 / 30.0 | 98.3 / 168.6 / 184.5 | 9.8 | 130 |
| R6E1 (Sol) | 16.2 / 22.2 / 29.4 | 94.5 / 163.4 / 239.0 | 10.0 | 115 |
| R6T1 (#166, frozen) | 18.2 / 1,357.5 / 1,658.6 | 93.7 / 9,042.8 / 11,116.6 | 309.9 | 854 |

Cold lookups after 4,096 edits (latency on, p50 / worst; block reads over 16 trials):

| Layout | One key | Four banks | Block reads one / four |
|---|---|---|---|
| R55 | 83.0 / 100.9 | 327.4 / 327.7 | 6,923 / 27,150 |
| Sorted R64 | 351.1 / 351.2 | 361.5 / 362.4 | 25,356 / 26,097 |
| R6E1 | 8.9 / 9.1 | 30.6 / 31.2 | 723 / 2,413 |
| R6T1 | 9.4 / 9.9 | 34.4 / 35.2 | 745 / 2,709 |

Compaction after 4,096 edits plus the 13-edit tail (latency on, one sample): R55 8,285 ms, sorted R64 5,836 ms, R6E1 595 ms, R6T1 1,774 ms. After compaction, one-key cold p50 is 33.9 / 12.0 / 10.9 / 11.0 ms (R55 / R64S / R6E1 / R6T1).

## Findings

1. **R6E1 meets its goal in this harness.** It keeps sorted R64's cheap durable edit (one sync, about 10 block programs per edit) and cold lookups stay flat as the log grows (one key about 9 ms with latency on at 128 and at 4,096 edits), while sorted R64's cold lookup grows from 15 ms to 351 ms and R55's from 19 ms to 83 ms. No R6E1 edit exceeded 3x its segment p50, including the 32-edit checkpoints.
2. **R6T1 pays for its front locator.** Its p50 edit is as cheap as R6E1's, but the 768 locator publications in the last segment (one per P=4 edits, exactly the 768 edits over 10x p50) cost 1.4 s (off) to 9 s (on) at p95 and 11 s worst. 310 block programs per edit on average against 10 for R6E1. This agrees with the [locator microbenchmark](LUNA_LOCATOR_168.md): the front rewrite cost grows with file length. It is a harness observation about this LittleFS configuration, not about R6T1's format on a different filesystem.
3. **Verification:** all four layouts passed fresh-process verification on the uncompacted log with an uncheckpointed 13-edit tail and again after compaction.
4. **R6E1's lookup recovery** replays at most the checkpoint window. Its boot-time cold read on the uncompacted log with a tail was 10.3 ms against 10.9 ms after compaction.

## Memory (observed, not equalised)

Heap minimum and sampled stack from the instrumented allocator: R55 36,072 / 3,840 B, R64S 35,744 / 4,544 B, R6E1 35,056 / 5,232 B, R6T1 35,984 / 4,512 B (min heap / sampled stack, compaction row). Resident store: 664, 824, 2,654 and 1,284 B. R6E1's resident size is above R55's 664 B cache budget; no padding to equal peak was attempted (Luna's #156 equal-memory run is separate). Sampled stack is not a proven peak.

## Limits

Emulator and a model of flash timing only. A single trace (Hills seed 2, 128 keys). Worst-case values are single samples per segment. No hardware, partial-program, torn-erase or power-loss claim. The independent recovery tests for R6E1 are the five #168 testing threads' work, not this report. Compaction is one sample per layout.

## Reproduce

~~~sh
export LUNA_C_LIB=TOOLCHAIN/xtensa-lx106-elf/xtensa-lx106-elf/lib
for M in 0 4 5 6; do   # R55, sorted R64, R6E1, R6T1
  LUNA_ONLY_MODE=$M python3 tools/luna_build_lfs.py TOOLCHAIN/xtensa-lx106-elf/bin /usr/lib/xtensa-lx106-elf build/m$M tools/luna_lfs_168.cpp
  for L in off on; do python3 tools/luna_run_168.py ESPEMU_STOP XTENSA_NM build/m$M --latency $L; done
done
python3 tools/luna_168_summarize.py build/summary build/m0 build/m4 build/m5 build/m6
~~~
