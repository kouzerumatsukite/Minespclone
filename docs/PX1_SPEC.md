# PX1 compression format

PX1 is a bit-packed byte codec built from a few small ops: literals, two move-to-front (LRU) caches, run-length and LZ copies, each in an absolute and a delta flavour. This document describes the bitstream as decoded by `tools/px1_decoder.py` (the reference), `firmware/minespclone/px1.h` and the JavaScript port in `/files`. Every worked example below was checked against the reference decoder.

- **Version:** 2026-12-09 (Minespclone V63bn)
- **Variants:** PX1 (8-bit symbols), PX2 (16-bit symbols, section 8)
- **Container used by Minespclone logs and `/files` transfers:** section 9

---

## 1. Conventions

- Bits are read **MSB first** within each byte, bytes in order.
- `n` = number of symbols output so far, `out[k]` = the k-th output symbol.
- `prev` = the last output symbol (starts as `delta_initial`, default 0).
- All symbol arithmetic is modulo 256 (PX1) or 65536 (PX2).
- Field widths below are in bits.

## 2. Decoder state

| State | Meaning |
|---|---|
| `out` | Every symbol output so far (LZ reads from it) |
| `abs` | 16-entry move-to-front cache of output values |
| `del` | 16-entry move-to-front cache of deltas `(x − prev)` |
| `prev` | Last output symbol |
| `delta_initial` | Value of the "symbol before the first one" (default 0) |

**After every output symbol `x`**, whichever op produced it:

1. `abs.touch(x)`
2. `del.touch((x − prev) mod 256)`
3. `prev = x`

**`touch(v)`**: if `v` is in the cache, move it to index 0. Otherwise insert it at index 0; when the cache already holds 16 entries, the entry at index 15 is dropped.

Both caches start **empty** (the *prefill* option starts both as `0, 1, …, 15`; both sides must agree on it). An op that names a cache index that does not exist yet is an error.

## 3. Variable-length fields

### Count (used by RAW, streams, RLE)

The stored value is `count − 1`.

```
c 4bits            first group:  1 continuation bit + 4 value bits
c 6bits            each further group while the previous c was 1
```

`value = (value << 6) | group`, starting from the 4-bit group. Examples (stored value → count):

| Bits | Stored | Count |
|---|---|---|
| `0 0000` | 0 | 1 |
| `0 1111` | 15 | 16 |
| `1 0000  0 010000` | 16 | 17 |
| `1 1111  0 111111` | 1023 | 1024 |

Cost: 5 bits up to 16, then 7 more bits per extra group.

### VLQ (used only by LZ)

The stored value is `value − 1`, in 7-bit groups, most significant group first. Each group is preceded by a continuation bit (1 = another group follows).

| Bits | Value |
|---|---|
| `0 0000000` | 1 |
| `0 1111111` | 128 |
| `1 0000001  0 0000000` | 129 |

## 4. Ops

Every op starts with a 3-bit opcode. Two opcodes (`110`, `111`) switch to LZ when their count field is exactly `0 0000` (count 1, which RLE never needs).

| Opcode | Op | Then | Output |
|---|---|---|---|
| `000` | Single LRU | `d` (1) + `iiii` (4) | 1 symbol from cache `d` (0 = abs, 1 = del) |
| `001` | RAW | count, then count × 8-bit symbols | the symbols as given |
| `010` | Fixed LRU stream, absolute | count, then count × 4-bit index | `abs[i]` each |
| `011` | Fixed LRU stream, delta | count, then count × 4-bit index | `prev + del[i]` each |
| `100` | Adaptive LRU stream, absolute | count of **groups**, then the groups (section 5) | `abs[i]` each |
| `101` | Adaptive LRU stream, delta | count of groups, then the groups | `prev + del[i]` each |
| `110` | RLE, absolute | count (≥ 2), then 8-bit value `v` | `v` × count |
| `111` | RLE, delta | count (≥ 2), then 8-bit delta `v` | `prev + v`, count times (a run of equal steps) |
| `110` + `0 0000` | LZ, absolute | VLQ distance, VLQ length | `out[n − dist]`, length times |
| `111` + `0 0000` | LZ, delta | VLQ distance, VLQ length | `prev + (out[s] − out[s − 1])`, length times |

Details:

- **Caches change while a stream runs.** Each index is looked up in the cache **as it is at that moment**, so the same index can mean different values within one op.
- **Single LRU** (`000`) is exactly 8 bits: `000 d iiii`.
- **LZ absolute:** `s = n − dist`, then output `out[s]` and repeat `length` times, with `n` growing as you go. A distance smaller than the length is allowed and repeats a pattern (`dist = 1` copies the last symbol).
- **LZ delta:** for each symbol, `s = n − dist` and `delta = out[s] − out[s − 1]`, where `out[−1] = delta_initial`. The output is `prev + delta`. This copies the *shape* of an earlier stretch at a new level.
- **Errors:** an LZ distance larger than `n`, or a cache index beyond the cache's current size, is an error. (A distance of 0 cannot be written: the VLQ minimum is 1.)

## 5. Adaptive stream groups

Each group is exactly **8 bits**: a prefix that picks how many indices follow, and how wide each one is.

| Group bits | Indices × width | Cache range |
|---|---|---|
| `10 abcdef` | 6 × 1 bit | LRU 0–1 |
| `110 abcde` | 5 × 1 bit | LRU 0–1 |
| `1110 abcd` | 4 × 1 bit | LRU 0–1 |
| `01 aabbcc` | 3 × 2 bits | LRU 0–3 |
| `00 aaabbb` | 2 × 3 bits | LRU 0–7 |
| `1111 aaaa` | 1 × 4 bits | LRU 0–15 |

The op's count field is the number of groups, not symbols.

## 6. End of stream

The bitstream has no end marker. Normally the decoder is told the expected number of symbols (carried outside the bitstream) and stops there; an op that would produce more than that is an error. Without a known size, the reference decoder stops when fewer than 8 bits remain, and those bits must all be zero. Padding up to the byte boundary is always zero.

## 7. Worked examples

Each line is the bitstream, its bytes in hex and what it decodes to.

| Bits (grouped by field) | Hex | Decodes to |
|---|---|---|
| `001 0 0001` `01001000` `01101001` | `21 48 69` | `Hi` (RAW, count 2) |
| `110 0 0100` `01000001` | `c4 41` | `AAAAA` (RLE, count 5) |
| `001 0 0001` `01100001 01100010` `110 0 0000` `0 0000001` `0 0000011` | `21 61 62 c0 01 03` | `ababab` (RAW `ab`, LZ dist 2 len 4) |
| `001 0 0000` `01000001` `010 0 0001` `0000 0000` | `20 41 41 00` | `AAA` (RAW `A`, fixed stream of 2 × `abs[0]`) |
| `001 0 0000` `00000000` `111 0 0010` `00000001` | `20 00 e2 01` | `00 01 02 03` (RAW 0, delta RLE step +1 × 3) |
| `001 0 0001` `01000001 01000010` `100 0 0000` `10 111111` | `21 41 42 80 bf` | `ABABABAB` (adaptive, one 6 × 1-bit group, all index 1) |

The last example shows why index 1 alternates: after `AB` the cache is `[B, A]`, index 1 picks `A` and moves it to the front (`[A, B]`), so the next index 1 picks `B`, and so on.

## 8. PX2 (16-bit symbols)

PX2 is the same bitstream with **16-bit symbols**: input bytes are read as little-endian 16-bit words.

- RAW symbols and RLE values/deltas are 16 bits wide.
- Cache entries and deltas are 16-bit, and arithmetic is modulo 65536.
- Counts, LZ distances and LZ lengths are in **symbols** (words), not bytes.
- Opcodes, count and VLQ encodings, cache indices and adaptive groups are unchanged.
- The input size must be even; the decoded words are written back little-endian.

Measured on RGB565 128×112 frames (Python prototype, `tools/px_lab/`): 12–26% of the original, against 15–33% for PX1 and 7–14% for gzip −9.

## 9. Minespclone stream container (`.px1` logs, `/files` transfers)

Used by `px1.h`, the `/files` page and `tools/px1log.py`. It wraps PX1 so a stream can be written in pieces, flushed at any time and survive a cut-off tail.

```
"PX1L"  0x01  0x0A           6-byte header: magic, version 1, log2(window) = 10
block*                        any number of blocks
```

Each block:

| Field | Bits | Meaning |
|---|---|---|
| magic | 4 | `0xA` |
| raw length − 1 | 9 | symbols this block outputs (1–512) |
| payload bytes | 11 | bytes of PX1 bitstream that follow (0–2047) |
| payload | 8 × payload bytes | PX1 ops producing exactly that many symbols, zero-padded to a byte |

The 24-bit block header is big-endian (MSB first, like the bitstream).

Rules:

- Decoder state (history, both caches, `prev`) **carries over** from block to block, so a block can only be decoded after the ones before it.
- An op never spans two blocks.
- LZ distances stay within the 1024-symbol window announced in the header (the firmware decoder keeps only that much history).
- A block whose header or payload is incomplete at the end of the data is a torn tail: everything before it is valid.
- There is no checksum; the transport (TCP, or LittleFS) is trusted, and `/files` uploads also check the final size.

### What the Minespclone encoder emits

`px1.h` (and the identical JavaScript port) uses a subset: RAW, fixed absolute LRU streams of 4 or more symbols, absolute RLE and absolute LZ, with a 1024-symbol window, a 128 × 4-way hash of 3-symbol prefixes, lazy matching and 256-symbol blocks. Decoders must still implement every op, since other encoders (for example `tools/px_lab/px1_encoder.py`) use all of them.

## 10. Known gaps in the spec

- **Count 1 in long form:** `1 0000  0 000000` also decodes to count 1. Under `110` / `111` it is read as the LZ escape, the same as `0 0000`. Encoders should only use the short form, and the spec could forbid the long form outright.
- **Adaptive groups with an empty cache:** the format does not say what a 1-bit index means when the cache holds only one entry; the reference decoder treats an index past the end as an error.
- **No end marker or checksum** in bare PX1 (section 6); the container in section 9 supplies lengths but no checksum.

## 11. Format v2 candidates (lab only, not adopted)

Nothing in this section is implemented in any decoder. The numbers come from `tools/px_lab` and are **size-only**: the new tokens are written with exact bit lengths, but no decoder reads them yet, so round trips are not checked. A v2 stream would carry format version byte 2 so that v1 decoders refuse it instead of misreading it.

Why the room exists: the log encoder emits only `001` RAW, `010` fixed LRU stream and `110` RLE/LZ. In v1 the LZ token costs about 30 bits (`110` + `0 0000` escape + VLQ distance + VLQ length), and literals are about 55% of the output bits. Under version 2, the opcodes logs never use (`011`, `111`) can be redefined. The delta forms they carry in v1 would be dropped from v2 streams.

### Candidate tokens

| Opcode (v2) | Token | Bits | Meaning |
|---|---|---|---|
| `011` | Short LZ | 3 + 10 (dist − 1) + 5 (len − 4) = 18 | distance 1..1024, length 4..35; longer or wider matches use the v1 `110` LZ |
| `111` | Repeat distance | 3 + slot (0 or 1) + 5 (len − 2) = 8 or 9 | copy from a remembered distance, length 2..33 |

Repeat slots: the decoder remembers the last 1 or 2 distances (`rep0` = most recent). A new LZ distance is pushed to the front. Using `rep1` swaps it to the front. This is "keep going with the same distance" after a run is interrupted: `[MENU-RENDER] full total=36752…` followed by `…38396…` resumes at the same distance after each changed digit. With two slots, a log that alternates two line types keeps both distances.

### Measured (21 captures, 2,873,283 B of text, 1024 B window)

| Setup | Output | Ratio | vs v1 |
|---|---|---|---|
| v1 (today) | 575,019 B | 20.01% | — |
| + short LZ | 502,224 B | 17.48% | −12.7% |
| + short LZ + 1 repeat slot | 460,850 B | 16.04% | −19.9% |
| + short LZ + 2 repeat slots | **448,871 B** | **15.62%** | **−21.9%** |
| + short LZ + 1 slot + sequence tokens | 459,483 B | 15.99% | −20.1% |
| + short LZ + 2 slots + sequence tokens | 448,828 B | 15.62% | −21.9% |

Match mix with 2 slots: 11,201 long, 35,049 short, 21,817 `rep0`, 6,079 `rep1`. Nearly 4 in 10 matches reuse a remembered distance.

Sequence tokens (every LZ token carries a 2-bit literal count, and up to 3 RAW literals ride inside it) are **not worth it**. About 36 KB of literals moved inline, but the 2 bits added to every token cancel the gain once two repeat slots exist.

Costs: the encoder state grows by 8 B (two distances). Encode speed on the host is unchanged within noise. Every decoder (`px1.h`, the /files page JS, `tools/px1log.py`) needs the two new tokens and the version check.

### Other ideas measured

- **Persistent dictionary** (V63cn): 1.6 KB of flash, held-out logs 22.9% → 20.2%. Parked by the owner. It is independent of the tokens above and could stack with them.
- **Patch then resume** (one token that changes one byte and continues the same match): estimated ~2% on top of short LZ. A `rep0` token after the changed byte does the same job, so it is probably redundant now.
- **Delta at distance** (literals coded as differences from the byte at the last match distance): measured in the same session and not a win (583,200 vs ~616,706 bits in that comparison); dropped.
- **Smaller window** (V63cl): 512 B saves 512 B of RAM, logs 20.0% → 23.1%.

Reproduce: `python3 tools/px_lab/px1_v2_gen.py`, then build `tools/px_lab/px1_v2_bench.cpp` with `-DV2_SHORT=1 -DV2_REP=2 -DV2_SEQ=0` (see `tools/px_lab/README.md`).
