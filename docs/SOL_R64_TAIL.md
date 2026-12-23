# R64 write amplification: delta frames, bank index frames, periodic locator (#157)

Experimental format **R6T1**, branched from the frozen #151 prototype `dbaa7cae670330abacedd2a7297da4bab2f4cf33`. Luna's harness and the #151 prototype are included unchanged. Nothing in firmware or production defaults changed. Evidence level is host file API only (level 2).

## Where R6B1 (#151) spends its bytes

Measured by parsing the file after the 4,096 interleaved Hills N=128 edits ([raw](benchmarks/sol_r64_tail_bytes.csv)).

| Component per durable edit | R6B1 | R6T1 I=8, P=4 |
| --- | ---: | ---: |
| Voxel record (same codec) | 73.4 B | 73.4 B |
| Frame header | 12.0 B | 13.5 B |
| Sparse index entries | 160.0 B (full 32-entry bank index every edit) | 22.5 B delta + 20.0 B index frames |
| idxPos trailer | 0 | 4.5 B |
| Locator slot write | 28.0 B | 7.0 B |
| **Total written** | **273.4 B** | **140.9 B** (R55: 73.4 B) |
| Syncs | 2 (frame, then locator) | 1 |

The full index copy per edit is 59% of R6B1 traffic and the locator is 10% plus a whole extra sync. On LittleFS an in-place locator rewrite also copies the prefix block, so locator publications matter more than their 28 B suggest (device-level cost is not measured here).

## R6T1 layout

Same file per 128-block region, same 4 logical banks of 64 keys, same voxel record codec. Prefix is magic, version and two 28 B locator slots.

- **Data frame** (record > 0): header, record, a **delta list** (keys changed in this bank since its last index frame, including this edit) and `idxPos`, the offset of the bank's last index frame (0 = none yet, delta is then complete).
- **Index frame** (record = 0): the full sparse index of one bank. It is appended in the same sync as the data frame once the bank holds `I` dirty keys.
- **Compaction frame**: bare record, never a head. Compaction ends each bank with one index frame.
- **Locator**: slot sequence, end, four bank heads. Published only every `P` edits and written inside the next edit's handle and sync. It describes the state the previous, already acknowledged edit made durable, so it can never claim bytes that are not on disk and needs no sync of its own. Slots alternate, and a publication overwrites the older slot.

### How a reader finds the tail after a torn update

1. Read both slots and choose the valid one with the higher sequence (checksum, `end` within the file, heads inside `end`). If both are damaged, replay from the start of the frames.
2. Replay frames forward from `locator.end` to the file size, validating each header and checksum and setting `head[bank]` to the newest frame of each bank. An incomplete final frame stops the replay and is truncated before the next append. A complete frame that fails its checksum fails closed.
3. Open one bank from its head frame: head delta + the one index frame at `idxPos`, merged (the delta wins). Offsets are range-checked and a bare or malformed head is refused.

Replay is bounded by `P` edits (at most `2P` frames including index frames), because a publication is due as soon as `P` edits sit after the last one. A stale locator, even older than that, still gives the right answer, only with a longer replay. Hot keys never grow the delta: it holds distinct keys, so it is at most `I` entries.

## Results

Hills preset 2, seed 2, N=128 keys, then 4,096 interleaved edits rotating banks (the #151 trace), per-edit durable write plus decoded readback. Host file API counts on a Linux container; timings include real `fsync`, are noisy, and are **not** board or LittleFS timings. Raw: [phases](benchmarks/sol_r64_tail_phases.csv), [full I×P sweep](benchmarks/sol_r64_tail_sweep.csv).

| Layout | Bytes / edit | Syncs / edit | Edit p50 / p95 / p99 / worst µs | Cold one-bank lookup after 4,096 edits: reads / bytes | Worst recovery scan of 80 cold opens: reads / bytes / frames | Compaction: bytes written / file bytes | Modeled peak B |
| --- | ---: | ---: | --- | --- | --- | --- | ---: |
| R55 | 73.4 | 1.00 | 164 / 240 / 364 / 2978 | 2115.2 / 77,650 | 2164 / 100,175 / n/a | 20,041 / 20,041 | 2,992 |
| R6B1 (#151) | 273.3 | 2.00 | 253 / 418 / 632 / 5786 | 5.0 / 463 | 5 / 702 / 1 | 31,414 / 31,386 | 2,128 |
| **R6T1 I=8 P=4 (pinned)** | **140.8** | **1.00** | 131 / 217 / 298 / 3729 | 15.0 / 1,093 | 17 / 1,981 / 7 | 21,845 / 21,817 | 2,196 |
| R6T1 I=8 P=1 | 161.8 | 1.00 | 139 / 238 / 333 / 690 | 9.0 / 652 | 11 / 1,034 / 4 | 21,845 / 21,817 | 2,196 |
| R6T1 I=8 P=8 | 137.3 | 1.00 | 112 / 166 / 228 / 411 | 25.0 / 1,800 | 27 / 3,109 / 12 | 21,845 / 21,817 | 2,196 |
| R6T1 I=8 P=16 | 135.6 | 1.00 | 112 / 166 / 284 / 702 | 43.0 / 3,234 | 43 / 4,986 / 20 | 21,845 / 21,817 | 2,196 |
| R6T1 I=4 P=4 | 152.8 | 1.00 | 135 / 228 / 342 / 2459 | 15.0 / 1,044 | 17 / 1,879 / 7 | 21,845 / 21,817 | 2,196 |
| R6T1 I=16 P=4 | 149.8 | 1.00 | 128 / 242 / 380 / 2386 | 15.0 / 1,188 | 19 / 1,989 / 8 | 21,845 / 21,817 | 2,196 |
| R6T1 I=32 P=4 | 210.7 | 1.00 | 149 / 297 / 439 / 2802 | 14.2 / 1,322 | 15 / 2,255 / 6 | 21,845 / 21,817 | 2,196 |

Reading the table:

- **Write cost:** pinned R6T1 writes 48% fewer bytes per edit than R6B1 and takes one sync like R55, but still writes 1.9x R55's bytes. Index size `I` has a minimum near 8 (delta grows with `I`, index frames shrink); pushing `P` past 4 saves under 5 B per edit more but doubles the replay.
- **Cold reads:** the price is the tail replay. A cold one-bank lookup costs 15 reads / 1.1 KB instead of R6B1's 5 / 463 B, and the worst open (tail at the maximum) costs 17 reads / 2.0 KB / 7 frames. R55 reads 2,115 reads / 77 KB there until it is compacted. P=1 shrinks the replay to 4 frames at 162 B/edit.
- **Compaction:** the replacement file is 21,817 B, 30% smaller than R6B1 and close to R55's 20,041 B, because a compacted bank is one record per key plus one index frame. Compaction time on this host is 3.4 ms vs 5.0 ms (R6B1) and 9.3 ms (R55).
- **Latency:** p50/p95 fall below R6B1 because of the single sync. Worst-case values here are host `fsync` outliers, not a flash property. The emulator's flash timing is still instant and the physical timing in espemu #63 is not applied, so latency tails must be re-measured on the board.
- **RAM:** modeled peak 2,196 B (R6B1 2,128 B, R55 2,992 B): one frame buffer, two stores (source and compaction output), one raw subchunk and the locator buffer, with the same 192 B allowance. It does not include filesystem buffers or the game. One bank's index is cached, so a write to another bank re-reads that bank's head and index frame (two frame reads on the write path; counted in the reads column).

## Replay and extra costs that remain

- Every cold open replays up to `2P` frames, 17 reads / 2 KB at P=4, and every write that switches bank rereads two frames.
- Superseded records still accumulate until compaction, like R55 and R6B1. The longer R6T1 log adds delta bytes, not read cost, to a lookup.
- Locator damage degrades to a full log replay (correct, linear), as in R6B1.
- A complete but corrupt frame in the replay window refuses the region instead of hiding edits. Corruption of an older frame before the locator is only noticed when that frame is read.

## Correctness checks (all pass)

`g++ -std=c++17 -O2 tools/sol_r64_tail.cpp -o sol-r64-tail && ./sol-r64-tail NEW_EMPTY_OUTPUT_DIRECTORY` runs 10,034 cases before timing:

- A write, sync or rename failure injected at **every** call of 40-edit scripts for six (I,P) configurations, including locator publications and index frames: the file is reopened cold, all 256 keys are compared with an independent model (acknowledged edits kept, the failed edit absent or whole), the edit is retried, the script continued and a compaction run.
- Every byte prefix of each edit of 24-edit scripts for three configurations, with the locator slot either before or after its update, then a *different* shorter edit and the identical retry, to catch torn-suffix remnants.
- Stale locators (older by 1 to P+3 publications), each or both slots damaged, a locator that claims more than the file holds, and a corrupt complete frame that must fail closed.
- Scripts include boundary keys 63/64/127/128/191/192/255/0, explicit air saved over live data, hot-key overwrites and second-bank files with identical keys.
- 700-edit random runs with random cold reopens and mid-run compaction; compaction failures injected at every write, sync, rename and remove; allocation refusal (no scratch) leaves the file unchanged and a later retry succeeds.

Two deliberate mutations (skip the index merge, skip tail truncation) fail the suite. The first fault-sweep version did not catch the missing truncation until a different, shorter edit was added after the cut, so that check is now part of the suite.

## Limits

Host file-API evidence only. Not run: espemu or LittleFS block counts, real power cuts (CutieDot's espemu power-cut tool from #61 is the next step), physical flash timing, device heap and largest block. R55 counters come from Luna's adapter; R6B1 and R6T1 come from the same measured file wrappers. Cold-read byte counts exclude LittleFS metadata reads.

## Conclusion

A bounded alternative exists and works: R6T1 cuts bytes per durable edit from 273 B to about 141 B and syncs from 2 to 1 without losing acknowledged edits in any injected case. It trades #151's near-constant 5-read cold lookup for a tail replay of at most 17 reads / 2 KB (P=4). It is still 1.9x R55's bytes per edit and its recovery path is more complex, so this does not change the recommendation to keep R55 as the default. It is the candidate to run on the espemu LittleFS harness (#152 style) next, with the P knob as the main latency/wear trade.
