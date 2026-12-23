# R6C1: append-only R64 checkpoints (#168)

Experimental candidate, continued by Claude on Sol's behalf from the frozen R6T1 prototype `68da71c` (PR #166). Sol had not pushed a candidate or footer design when this was written, so this is Claude's design for the #168 brief, not Sol's. Sol's branches are untouched. R55 stays the default. Evidence level: host file API only (level 2). No espemu, LittleFS or hardware run yet.

## What changed against R6T1

R6T1 rewrites a 28-byte locator slot at offset 8 or 36 every P edits. On LittleFS that copies the file suffix (the #156 amplification Astra pointed at). R6C1 never rewrites a byte in place.

- Prefix is only magic and version (8 B, written once).
- Every frame ends with a 4-byte trailer holding its total length, so a reader can walk backwards from EOF.
- The locator is replaced by a **checkpoint frame** (bank 4, 4 head offsets) appended in the same write and sync as an edit, once every P edits. It describes a state that is durable together with it.
- Data frames (record + delta list + idxPos), index frames and bare compaction frames are as in R6T1.

## Durable acknowledgment and recovery rules

- An edit is acknowledged when its single sync returns. One sync per edit, explicit air kept.
- **Normal open:** read the last 4 bytes, validate the frame ending there, step back by trailer lengths until a checkpoint or the file prefix. At most 2P-1 frames (suite asserts <= 2P). The newest frame seen per bank is its head, the checkpoint supplies the rest.
- **Damaged tail** (walk back fails): forward scan of the whole file, validating every frame. Linear in file size, the worst fallback. The scan ignores checkpoints, it already knows every head.
  - A final frame that is incomplete, or complete with a bad checksum, is treated as torn and cut off at the next append. A power cut cannot tell it apart from flash corruption, so the last frame cannot be protected from rot.
  - A bad tail longer than one edit's write (`maxWrite` = 1,252 B) fails closed, and so does a bad header followed by valid frames.
  - A damaged index or checkpoint frame with valid bytes after it is skipped (redundant).
  - A damaged data frame with valid bytes after it fails closed (region refused).
- **Bank index damage:** if a bank's head or index frame fails validation, that bank's index is rebuilt from every valid data frame (last wins). Only header-field damage (first 8 bytes) of a redundant frame still refuses a bank, because it cannot be proven not to be a data frame.
- Forged or stale checkpoint heads are only hints: wrong bank, past EOF, before the prefix or self-referencing all fall back to rebuild or scan.
- Compaction ends with a checkpoint and keeps the `.tmp`, `.bak`, rename dance. No cross-file generation id is needed any more, because no locator sequence exists to compare.
- `compact()` of a file that was never created returns **true** and creates nothing (same as R55). R6T1 returned false.

## Results (host, `sol_r64_ckpt.cpp`, Hills N=128, 4,096 edits)

Raw: [sweep](benchmarks/sol_r64_ckpt_sweep.csv), [phases](benchmarks/sol_r64_ckpt_phases.csv). Host `fsync`, noisy, not board timing.

| Layout | Bytes/edit | Syncs/edit | p50 / p95 µs | Cold one-key reads / bytes | Worst open of 80: reads / bytes / frames | Compaction file B | Modeled peak B |
| --- | ---: | ---: | --- | --- | --- | ---: | ---: |
| R55 | 73.4 | 1 | 142 / 242 | 67 / 1,234 | 2164 / 100,175 / n/a | 20,041 | 2,992 |
| R6B1 (#151) | 273.3 | 2 | 164 / 292 | 4.3 / 294 | 5 / 702 / 1 | 31,386 | 2,128 |
| R6T1 I8 P4 (frozen) | 140.8 | 1 | 95 / 200 | 14.3 / 566 | 17 / 1,981 / 7 | 21,817 | 2,196 |
| **R6C1 I8 P4** | **146.3** | **1** | 91 / 176 | 9.3 / 302 | 22 / 1,547 / 7 | 22,321 | 2,144 |
| R6C1 I8 P1 | 170.3 | 1 | 92 / 171 | 9.3 / 302 | 10 / 730 / 3 | 22,321 | 2,144 |
| R6C1 I8 P8 | 142.3 | 1 | 95 / 171 | 9.3 / 302 | 35 / 2,538 / 11 | 22,321 | 2,144 |
| R6C1 I8 P16 | 140.3 | 1 | 94 / 167 | 9.3 / 302 | 61 / 4,892 / 20 | 22,321 | 2,144 |

R6C1 costs about 5 B per edit more than R6T1 (4-byte trailers, 32 B checkpoint every P) and removes the in-place locator rewrite. It is still 2x R55's bytes per edit. Whether that wins on LittleFS needs Terra's placement controls and Luna's ESPemu runs: not measured here.

## Correctness suite

`g++ -std=c++17 -O2 tools/sol_r64_ckpt.cpp -o sol-r64-ckpt && R6C1_SUITE_ONLY=1 ./sol-r64-ckpt NEW_EMPTY_DIR` (without the variable it also runs the benchmark): **11,664 cases pass**.

- Failure injected at every write, sync and rename of 40-edit scripts, 6 (I,P) configs, then cold reopen, retry, script, compaction.
- Every byte prefix of every edit of 24-edit scripts (3 configs), a different shorter edit after the cut, and a check that the torn suffix is gone (bounded open).
- Garbage tails (1-1,000 bytes, three fills), over-long tail fails closed, bad last frame, zeroed half frame, forged checkpoints.
- Single-bit flips of bits 0 and 7 of every byte of one 14-edit image per config: **0 wrong answers**, 2,518 of 5,406 opened every key exactly, 46 header-field cases refused a bank.
- 700-edit random runs with cold reopens and compaction, 4x2 compaction fault sweeps, allocation refusal, missing-file compact.
- Mutation self-check, 8 planted faults (no tail truncation, checksum off, backward walk not checking frame end, checkpoint never written, mid-file data skip, chainLow check off, index overriding delta, sync skipped): all 8 killed. The bounded-open check was added because the first run let "no tail truncation" survive.

An exhaustive cut test found one real bug during development: a torn tail whose 4 bytes looked like a trailer made the backward walk accept a frame that did not end at EOF. Fixed by requiring header length == trailer length.

## Tester findings against R6T1 and what R6C1 does

| Finding | R6C1 |
| --- | --- |
| Complete last frame with bad checksum refuses whole region | Treated as torn, previous state kept, append works |
| Damaged last index frame refuses its bank | Bank index rebuilt from data frames |
| Locator head into another bank gave 15 wrong keys | No locator. Forged checkpoint head: bank check, rebuild. 0 wrong answers |
| Offsets past EOF | Checkpoint rejected, scan |
| Verifier missed 7 of 19 planted faults | Equivalent mutants here killed; no-sync, checksum and cut-bound mutants specifically added |

## Not covered

Real power loss, LittleFS block counts, physical flash, heap on device, lossy-sync fault models (a medium that persists later bytes before earlier ones), multi-bit corruption beyond the two-bit-per-byte fuzz. The firmware does not use R6C1.
