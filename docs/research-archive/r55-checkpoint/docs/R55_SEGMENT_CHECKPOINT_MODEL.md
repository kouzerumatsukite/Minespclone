# Aligned R55 checkpoint segment encoding study
2026-12-23 13:49 WITA (UTC+08:00) — CutieDot
Based on R55 live batching draft #173, exact parent e1f76337eaa61fa452908e503b239bca747bb809.

## Kouzy's proposal
An append-only dirty-overlay file divided into fixed-size logical segments. Original header and records in the first segment; each subsequent segment begins with a cumulative sorted checkpoint of the latest record offsets through the preceding committed overlays, followed by more records. The current tail grows by append, never pre-written to fill the rest of the segment. A complete record does not cross a segment boundary in this model; any remaining bytes in a finished segment are logical padding. The latest segment start can be computed directly from EOF without a mutable front locator.

```text
offset 0      [original header | R55 edits ... | pad]
offset 4096   [sorted checkpoint of earlier edits | edits ... | pad]
offset 8192   [sorted checkpoint of earlier edits | edits ... | open EOF]
```

**This is a host format-sizing / serialization model, not a new storage backend.** Keep format and production R55 unchanged. R55's existing reader cannot interpret embedded checkpoints; a new versioned dirty log or explicit compatibility strategy is required.

## Adaptive representation

An illustrative 16-byte checkpoint header: magic 4, version 1, mode/bit-width 1, payload length 2, prior committed-record-end 4, CRC32 4. Keys are ascending. Choose:
- Dense 64 offsets (0 = absent) or sparse 64-bit presence bitmap followed by offsets only for present keys.
- Absolute offset or 32-bit base (minimum live offset) plus unsigned `offset-base+1`; absent dense entries remain zero. A relative narrow range can fit even when a log itself is far larger than 64 KiB.
- Fixed 16/32-bit absolute, adaptive byte-aligned 8/16/24/32-bit, or optimal bit-width 1–32. The model picks the smallest legal checkpoint including bitmap/base overhead. Ties favor direct and dense forms. Bit packing saves metadata bytes, but decoding costs MCU CPU and complexity; not timed here.
- Dense becomes preferable when bitmap overhead exceeds the omitted offsets. The bitmap plus sorted keys gives an unambiguous rank; no separate key byte needed.

Checkpoint CRC validates the metadata bytes, not the referenced edits or durability of the underlying file. The reader checks mode, size, CRC, covered-end, canonical padding and range; the model additionally verifies every restored offset points to the correct key, and replays the current overlay tail after every edit. Real reads must validate each referenced R55 record's key/checksum.

## Actual R55 record lengths, simulated segment packing
Each workload 4,096 edits encoded through the existing production R55 append codec. Four round-robin traces touch 4/8/16/64 keys repeatedly; clustered 64 touches one key for 64 consecutive edits before moving to the next; noisy64 uses pseudorandom incompressible raw voxels. Explicit-air every ninth record. All paths are in-memory disposable test fixtures, not actual LittleFS writes. Overhead includes the 16-byte original header, all checkpoint bytes, and alignment padding between segments; final unused capacity is not counted. Compared 256/512/1024/2048/4096/8192 B segments. Rows with possible=0 are an infeasible framing configuration; ignore their partial-run metrics.

| 4 KiB segments | Original log B | Full 32-bit | Sorted absolute 16/32 | Adaptive byte-aligned | Adaptive bit-packed |
|---|---:|---:|---:|---:|---:|
| 4 hot keys | 274,108 | 8.68% | 2.01% | **1.98%** | 1.98% |
| 8 hot keys | 274,111 | 8.60% | 2.48% | **2.01%** | 2.01% |
| 16 hot keys | 274,100 | 8.66% | 2.61% | **2.60%** | 2.57% |
| 64 hot keys | 274,107 | 8.60% | 7.78% | **4.53%** | 4.47% |
| 64 clustered | 273,802 | 8.77% | 4.90% | 3.96% | **3.39%** |
| 64 noisy | 987,360 | 7.83% | 7.83% | 7.82% | 7.82% |

The sorted byte-adaptive checkpoint itself is 40–44 B for 8 keys and 144–148 B for the round-robin 64-key trace; the optimal bit-width variant is 36–38 B and 112–124 B respectively. Most 64-key round-robin checkpoints benefit from a relative base even beyond 64 KiB. **Packing caveat:** in the noisy trace checkpoint size drops substantially but padding rises, so every variant has almost exactly the same final segment count and total logical bytes. 256 B cannot generally hold a complete R55 record (up to 270 B) plus checkpoint, and the noisy trace demonstrates infeasibility. 8 KiB reduces overhead further, but almost doubles worst tail scan; 4 KiB is the preferred initial latency/space compromise. None of these values is physical LittleFS write amplification.

[Raw model results for all 144 cases](benchmarks/r55-segment-checkpoint-model.csv).

## Validation and remaining gates
Host ASan+UBSan passed 2,080 checkpoint encode/decode comparisons across sparse/dense randomized index shapes, every byte-prefix truncation, and one bit flip per checkpoint byte; model cold index parity checked at each committed edit for feasible configurations. No real flash writes, ESPemu latency, or recovery behavior are implemented/proven by this test.

Next, design a versioned, strictly append-only segment framing with record-length bounds and CRC-protected checkpoint; couple checkpoint publication with first following acknowledged edit so no new edit is accepted through an invalid header. Do not assume a 4 KiB *logical* segment equals a LittleFS erase block. A short or unreadable file is not proof of an interrupted append; never truncate acknowledged edits because a read failed. On a genuinely incomplete final segment, recover previous valid checkpoint and its complete records. Ambiguity between cold shortening and a torn append, corruption in a checkpoint header, and old firmware opening the new format need explicit treatment. Test every checkpoint/record/padding cut, short or failed read, ENOSPC, compaction/reuse, tail recovery and actual LittleFS program/erase costs. Prefer byte-adaptive first for simplicity; only select bit-packed if physical savings justify decoding cost. Preserve ordinary live R55 as conservative default.

## Reproduction
```sh
g++ -std=gnu++17 -O2 -g -fsanitize=address,undefined -I. tests/cpp/r55_segment_checkpoint_model_test.cpp -o /tmp/r55-seg-model -lm
ASAN_OPTIONS=detect_leaks=0 /tmp/r55-seg-model > /tmp/r55-segment-model.csv
```
