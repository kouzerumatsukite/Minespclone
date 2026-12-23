# R64 bank-local recovery prototype (#151)

The experimental R6B1 file covers a 128-block region with four 32-block logical banks. It uses a separate extension and the existing voxel record codec. The prototype runs in the host harness and uses disposable directories.

## File layout and recovery

- The first 64 bytes contain the format identifier and two alternating 28-byte locator slots. Each slot contains a sequence, the end of the indexed log prefix, four bank heads and a checksum.
- Each appended frame contains a 12-byte checked header, one encoded voxel record and the selected bank's sorted sparse index. An index entry is one local key byte and one 32-bit frame offset. It holds at most 64 entries. Explicit air is a present record with an empty voxel payload.
- The writer syncs the frame before publishing and syncing a locator. A locator is a hint. If publication fails after the frame sync, recovery starts at the older valid locator and checks the tail. A normal cold lookup reads the header, one bank's index frame and the selected record. A stale locator may make recovery scan frames from other banks. If both locators are damaged, recovery validates the full log. An incomplete suffix can be trimmed before the next edit. A complete corrupt frame seen during replay fails closed.
- Compaction streams live records from one source bank at a time and reuses the same frame scratch in the replacement writer. It syncs the replacement, moves the primary to a backup and publishes the replacement. The backup remains available if publication is interrupted. One live region file is used in steady state. Initial publication and compaction can create temporary files.

This tests a full sparse index per edit as a deliberately simple latency baseline. With a populated bank, the edit can write up to 320 index bytes plus framing and the locator. The extra sync protects ordering between the immutable frame and its locator. A later design can evaluate periodic indexes or smaller checkpoints if it can bound the normal recovery tail and preserve the durable commit rule.

## Reproduction

Use the frozen `dbaa7cae670330abacedd2a7297da4bab2f4cf33` commit for R6B1. The [write efficiency follow-up](SOL_R64_WRITE_EFFICIENCY.md) uses the same harness entry point for R6B2.

The R55 comparator calls Luna's actual adapter from commit `218793308d846a9bbc949d608cd052d2e1851787`, based on R55 `a3af8cbc8453c42f171c9679d867a8b5ab9ce20f`. Both use Hills preset 2, seed 2, the first 128 keys from Luna's seed-42 order, and identical generated records and edits. The longer workload rotates banks on each of 4,096 edits. Both paths time durable write plus decoded readback. Each cold batch resets the engine indexes while the host filesystem stays mounted. Four-bank samples perform one lookup per bank. Compaction has one timing sample per format.

```sh
g++ -std=c++17 -O2 tools/sol_r64_recovery.cpp -o sol-r64
./sol-r64 NEW_EMPTY_OUTPUT_DIRECTORY > sol-r64.csv
```

The output directory must not exist. Correctness checks run before timing. They cover negative region coordinates, boundaries at Y=31/32, 63/64 and 95/96, key `0xFF`, repeated keys in a second physical bank, explicit air, missing keys, unavailable scratch and 55 injected failure cases across creation, append and compaction. They also check a stale locator, damage to both locator checksums and a fully corrupt frame. The benchmark checks all 256 keys against the independent latest-record reference after compaction.

## Host measurements

Windows / MinGW, file API counts. Raw results are in [sol_r64_recovery.csv](benchmarks/sol_r64_recovery.csv).

| Workload | R55 | R64 bank index |
| --- | ---: | ---: |
| Hills cold, one bank, reads / application read bytes per sample | 67.25 / 1,234 | 4.31 / 295 |
| Hills cold, four banks, reads / application read bytes per sample | 264 / 4,568 | 14 / 931 |
| After interleaving, cold one bank, reads / application bytes per sample | 2,115.25 / 77,650 | 5 / 463 |
| After interleaving, cold four banks, reads / application bytes per sample | 8,456 / 305,466 | 17 / 1,626 |
| After compaction, cold one bank, reads / application bytes per sample | 4 / 119 | 5 / 467 |
| 4,096 edits, bytes written / syncs | 300,612 / 4,096 | 1,119,636 / 8,192 |
| 4,096 edits, p50 / p95 / worst | 1.44 / 2.30 / 28.61 ms | 1.90 / 2.56 / 42.81 ms |
| First compaction, time / application bytes written | 190 ms / 14,557 | 48 ms / 25,930 |
| Model peak for storage and compaction | 2,992 B | 2,128 B |

R64 checks exactly one index frame per requested bank in the healthy cold path, even after interleaving. Its cold recovery wins on the long overlay. R55 reads fewer bytes after compaction and writes fewer bytes per edit. R64 occupies 25,902 B after compaction versus 14,557 B for R55. The R64 peak is an explicit workspace estimate covering one frame and codec scratch, two store objects during compaction, one raw subchunk, the locator read buffer and a 192 B allowance for small locals. It fits the modeled R55 ceiling by 864 B. Neither estimate includes filesystem buffers, compiler spill, allocator metadata or the game. The file API byte counts do not establish flash wear.

The fault harness injects short writes, failed finish calls and failed renames/removals. It reopens from disk with cold in-process state. Host file sync and rename failures model call boundaries. Real power cuts, directory durability, LittleFS block operations, device frame times, and device heap are unverified. A complete malformed frame encountered during replay intentionally makes the file unreadable rather than silently hiding edits. Locator recovery can become linear after extensive locator damage.

Keep R55 as the default. Hand this prototype to the LittleFS/espemu comparison as a recovery baseline. Before considering it for production, test whether reducing locator publications or sparse-index snapshots can lower edit size and sync count without losing the bounded healthy read or allowing a stale checkpoint to hide committed data.
