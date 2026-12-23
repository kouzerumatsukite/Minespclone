# R55 aligned checkpoint log
2026-12-23 14:45 WITA (UTC+08:00) — CutieDot. Based on V64ds; see the [archived sizing study](research-archive/r55-checkpoint/docs/R55_SEGMENT_CHECKPOINT_MODEL.md).

## Scope and safety

This is the actual regionstore writer, cold reader, dirty index and compaction path, not the earlier sizing model. 2026-12-23 17:00 WITA (UTC+08:00): Kouzy elected to enable it by default for new tall-world overlays. Set `MINESPCLONE_R55_SEGMENT_CHECKPOINTS=0` to create original MR logs instead; already-segmented tall overlays remain readable and appendable with either value. A fresh/empty dirty file in the isolated `/tN` namespace uses the versioned format; pre-existing MR logs continue in their original representation, and `/wN` remains unchanged. Snapshot and backup formats are unchanged, without any migration. After a successful compaction a new tall dirty file starts the segmented representation. An older firmware cannot load the new tall overlay records; compact with a checkpoint-capable build first (and back up the save) before downgrading to older firmware. No physical-board durability claim. Rebased onto V64dt with default-on save debounce: both defaults compile in NoSDK at 160 MHz (IRAM 29,044/32,768 B, DRAM 12,816 B, IROM 397,596 B). The 12,394 boundary replay cases, opt-out coexistence, tall banks, live batch reads, deferred verification and debounce regression pass together; this is not yet a combined performance benchmark.

## Wire format

Logical segment length = 4096 bytes (not a LittleFS physical erase sector). The head is written only when a new segment is needed; the active segment is never pre-padded.

```text
0       [R5S1 header, empty index | MR records ... | zero padding]
4096    [R5S1 header + cumulative index | MR records ... | zero padding]
8192    [R5S1 header + cumulative index | MR records ... | EOF]
```

Every sector-aligned header is 20 bytes:

| Offset | Description |
|---:|---|
| 0–3 | ASCII R5S1, distinct from legacy MR |
| 4 | Version 1 |
| 5 | Mode: bits 0–1 encode offset width minus 1 (1–4 bytes), bit 2 presence bitmap, bit 3 base-relative |
| 6–7 | Payload byte count, little endian (0–256) |
| 8–11 | Covered prefix boundary, equal to this segment's file offset |
| 12–15 | CRC32 of index payload |
| 16–19 | Independent CRC32 of bytes 0–15, including the framing and payload CRC |

The initial header has a zero-byte index. Every later index contains the latest MR record's physical file offset + 1 for each of the 64 local keys through the preceding segment. Choose the smallest of dense versus sparse, direct versus base-relative, 8/16/24/32-bit offsets. In sparse mode an 8-byte presence bitmap precedes ascending-key offsets; relative mode prepends a 4-byte minimum live offset, storing nonzero entries as offset - minimum + 1. The record itself is unchanged (10-byte MR header, 0–260 compressed payload). When a record doesn't fit, fill only the completed segment's leftover bytes with zeros, then append the next header/index and complete MR record. Padding does not consume a key or change its value.

## Recovery and bounds

- A normal cold read identifies the newest segment from EOF, validates the protected header and index, then scans its tail only. The index is still cached as 64 offsets; subsequent lookups seek to the MR record and validate its key, length and checksum. No new persistent heap buffer: the existing 260-byte read scratch is reused. The cache entry grows from 332 to 336 bytes (+4/cache entry, +8 for two entries).
- The header and payload have separate checksums. If the complete newest index payload CRC fails but its framing remains valid, reconstruct from the immediately preceding valid checkpoint, replay its entire tail, skip the damaged index using the independently checked framing, then replay **all** complete newest records. A malformed complete header, previous checkpoint failure, invalid record, or unexpected short/failed I/O fails closed. Never use a read failure alone to truncate or fall back to an older value.
- A structurally incomplete newest segment or MR tail at actual reported EOF is repairable; previous committed records are preserved. A partial padding suffix is removed only on a subsequent append; a complete padding segment without a checkpoint is valid. A failed write invalidates the index. Recovery still cannot distinguish external truncation of an acknowledged tail from a power cut in an uncommitted append; an independently persisted acknowledgement oracle is needed to establish durability in adversarial shortening tests. Two consecutive damaged checkpoints fail closed rather than guessing.
- Normal cold indexing reads at most one logical segment plus a 4-byte format probe; fallback reads another complete segment. In both cases metadata reads are not physical erase-block claims. A checkpoint's CRC authenticates its offset table against accidental corruption, not underlying record durability. Compaction checks/decompresses each latest record and rewrites the usual R55 snapshot.
- Existing legacy MR dirty files remain readable. The portable scene converter recognizes complete segmented tall overlays, verifies checkpoint framing, CRCs, offsets against the sequential MR history and record checksums, then reads voxel data through the engine. It rejects malformed/incomplete interchange files rather than silently recovering them. Existing Arduino flush/close status limitations are unchanged; this is not a replacement for instrumented hardware power-cut testing.

## Results

Host sanitizer regression (`tests/cpp/r55_segment_live_test.cpp`) stores actual voxels with the real regionstore/codec. It cold-reloads after every byte-prefix cut across the first header and 4 KiB boundaries, then appends a different edit and reloads again. It also tests checkpoint-payload CRC recovery, complete header corruption, persistent read/short-read faults, legacy coexistence, snapshot compaction, explicit air records and append after compaction. 12,394 byte-cut cases passed (22 segment crossings plus the first header), with a final 91,640-byte segmented log versus 85,212 legacy record bytes; cold index read 1,532 bytes.

ESP8266 NoSDK at 160 MHz, 80 MHz flash, upstream LittleFS, ESPemu a5c78a2 with measured flash delay on. 96 identical mostly incompressible edits over 63 keys (including explicit air); paired runs in one experiment-enabled firmware. The legacy and segmented stores are verified byte-for-byte at the voxel level after cold cache invalidation.

| Metric | Legacy R55 | 4 KiB checkpoint |
|---|---:|---:|
| Dirty-file bytes | 23,968 | 25,804 |
| Total append time (96 edits) | 6,849.346 ms | 7,800.720 ms |
| Cold index time | 33.562 ms | 12.178 ms |
| MR records scanned | 96 | 4 |

2.76x cold-index speedup, +7.66% logical file bytes, +13.89% total append time in this high-entropy workload. This is one controlled emulator sample, not a terrain-general or physical-board result. It confirms the desirable bound but also makes the write/space tradeoff visible. The uncut probe initializes 16 previous edits (3,852 bytes), then the next new edit crosses the 4 KiB boundary. Reboot checks all 16 acknowledged edits byte-for-byte; the in-flight 17th edit must be absent or exact, then retry completes and reloads it. The same known fixture is replayed across ESPemu ROM program/erase power cuts. **63/63 actual ROM mutation cuts passed**: all 21 reached mutations, before, during (17 or 64 bytes), and after mutation, across 57 page programs and 6 erases. 61 reboots had no new edit and retried it; 2 found the exact new edit already committed. Eleven higher operation requests were not reached; those are not passes. [Timing CSV](benchmarks/r55-segment-live-nosdk.csv) · [Cut CSV](benchmarks/r55-segment-boundary-cuts.csv). This covers one controlled real-LittleFS segment transition, not a repeated random-edit/compaction power-cut chain.

NoSDK probe image linked at IRAM 29,032/32,768 B, DRAM data+BSS 12,792 B, IROM 400,316 B; includes the disposable test harness. Do not flash the probe on a personal world. No actual hardware validation.

## Reproduce
```sh
g++ -std=gnu++17 -O1 -g -I. -fsanitize=address,undefined tests/cpp/r55_segment_live_test.cpp -o /tmp/r55-segment-live -lm
ASAN_OPTIONS=detect_leaks=0 /tmp/r55-segment-live
OUT_DIR=/tmp/r55-segment-probe MAIN_MHZ=160 FLASH_MHZ=80 bash tools/r55_segment_probe_build.sh
python3 tools/r55_segment_probe_run.py /path/to/esp8266emu /tmp/r55-segment-probe/app.bin /tmp/r55-segment-runs 1:0 1:17 1:after 2:0 2:64 2:after
```
