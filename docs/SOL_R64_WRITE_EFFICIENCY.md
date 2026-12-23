# R64 write efficiency follow-up

The frozen R6B1 prototype remains available at `dbaa7cae670330abacedd2a7297da4bab2f4cf33` for Luna. This branch tests R6B2 on disposable host saves. The different format magic makes the two test formats incompatible.

R6B2 replaces the sorted sparse index on most edits with a four-byte pointer to the preceding frame in the same bank. Every eighth or sixteenth edit in a bank carries a complete index. A healthy cold lookup walks at most one checkpoint and 7 or 15 delta frames in that bank. The reader validates each frame and checks that its previous offset strictly decreases, then applies deltas oldest first. Compaction writes a final checkpoint in each populated bank. Stale or damaged locators still trigger tail or full-file validation, respectively.

The writer keeps the frozen prototype's two syncs. It syncs the data before publishing the locator, and replay can recover a synced edit before its locator is published. The benchmark counts logical file writes. LittleFS program/erase traffic and timing on devices are outside these results.

## Results

Windows/MinGW with Luna's pinned R55 adapter and Hills N=128 trace. The long trace rotates across four banks for 4,096 edits, including decoded readback. Cold samples clear the store indexes while the host filesystem stays mounted. R6B1 counts come from the pinned run of the same trace. Raw R6B2 and R55 results are in [sol_r64_write_efficiency.csv](benchmarks/sol_r64_write_efficiency.csv).

| Metric | R55 | Frozen R6B1 | R6B2 every 8 | R6B2 every 16 |
| --- | ---: | ---: | ---: | ---: |
| Bytes written over 4,096 edits | 300,612 | 1,119,636 | 562,580 | 521,620 |
| Syncs per edit | 1 | 2 | 2 | 2 |
| Cold single-bank reads after 4,096 edits, mean | 2,115.25 | 5.00 | 10.25 | 16.25 |
| Cold four-bank reads after 4,096 edits, mean | 8,456 | 17 | 41 | 73 |
| File bytes after compaction | 14,557 | 25,902 | 17,514 | 16,959 |
| Modeled peak storage and compaction workspace | 2,992 B | 2,128 B | 2,228 B | 2,228 B |

The eight-edit interval cuts logical bytes written by 49.8% from R6B1 and drops the ratio against R55 from 3.72× to 1.87×. The sixteen-edit interval saves an additional 40,960 B across the full trace, while increasing cold single-bank reads by 59% over the eight-edit interval. In the same run, edit p95 was 2.09 ms for R55, 2.84 ms for R6B2/8 and 2.92 ms for R6B2/16. Host file sync dominates some timings. The RAM model adds 100 B over R6B1 for additional store fields and fixed arrays used to replay up to 15 deltas. It excludes platform buffers and compiler stack overhead.

Use the eight-edit variant as the next LittleFS comparison. R55 remains the default pending device measurements. Physical power loss, device heap and the actual cost of the extra sync remain open.

## Reproduction and validation

```sh
g++ -std=c++17 -O2 tools/sol_r64_recovery.cpp -o sol-r64-delta
./sol-r64-delta NEW_EMPTY_OUTPUT_DIRECTORY > delta.csv
```

The harness reruns the 55 injected creation, append and compaction cases, plus eight failures at the two checkpoint boundaries. It checks the maximum replay length at each interval, rejection of a checksummed self-link, stale/damaged locators, explicit air, allocation refusal, and all 256 keys against the latest-record reference after compaction. These are host failure injection tests.
