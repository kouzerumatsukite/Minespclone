# PX1 compression format (version 3)

PX1 is a byte codec built from a few small ops: literals, a move-to-front (LRU) cache, and LZ copies that can reuse the last distance or a recent (distance, length) pair. Every op is a whole number of bytes. This document describes **format version 3** (V63do: the PX1-K opcode layout of version 2, owner's design, with two op layouts chosen by the stream's window), as implemented by `firmware/minespclone/src/log/px1.h`, the JavaScript in the `/files` page (`device_files.h`) and `tools/px1log.py`. The four implementations are tested against each other (`tests/cpp/px1_codec_test.cpp`, `tests/files/page_test.js`: the JS encoder matches the firmware byte for byte). Every worked example below was checked with `tools/px1log.py`.

- **Version:** 2026-12-10 (Minespclone V63do). Versions 1 (V63bk–V63cq) and 2 (V63cr–V63dn) are not readable any more; their codecs are kept only as lab bases in `tools/px_lab/px1_v1.h` and `tools/px_lab/px1_v2.h`.
- **Container used by Minespclone logs and `/files` transfers:** section 7
- **How version 3 was chosen, with measurements:** section 11; version 2: section 10

---

## 1. Conventions

- Bits are read **MSB first** within each byte, bytes in order. Every op starts on a byte boundary.
- `n` = number of bytes output so far, `out[k]` = the k-th output byte.
- Field widths below are in bits.

## 2. Decoder state

| State | Meaning |
|---|---|
| `out` | Every byte output so far (LZ reads back at most the window from the header) |
| `abs` | 16-entry move-to-front cache of output values, starts empty |
| `lastDist` | Distance of the last LZ op, starts at 0 (none) |
| `pairs` | The most recent (distance, length) pairs of LZ ops, most recent first, starts empty: **64** entries in the near layout, **32** in the far layout |
| layout | From the header's window (section 4): near (256–1024 B) or far (2048 B) |

**After every output byte `x`**, whichever op produced it: `abs.touch(x)`.

**`touch(v)`** (both lists): if `v` is in the list, move it to index 0. Otherwise insert it at index 0; when the list is full, the last entry is dropped.

**Every LZ op** (relative, pair slot, short, long, continue) sets `lastDist` to its distance and touches its (distance, length) pair in `pairs` **before** copying.

## 3. Variable-length fields

### Count (RAW, LRU stream, continue, relative; long LZ distance)

The stored value is `count − 1`.

```
c xxxx             first group:  1 continuation bit + 4 value bits
c xxxxxxx          each further group while the previous c was 1 (8 bits, so ops stay byte-aligned)
```

`value = (value << 7) | group`, starting from the 4-bit group.

| Bits | Stored | Count |
|---|---|---|
| `0 0000` | 0 | 1 |
| `0 1111` | 15 | 16 |
| `1 0000  0 0010000` | 16 | 17 |
| `1 0001  0 1111111` | 255 | 256 |

The first group always shares a byte with its 3-bit opcode, so `opcode + count` is 1 byte up to 16 and 2 bytes up to 2048.

### VLQ (long LZ length only)

The stored value is `value − 1`, in 7-bit groups, most significant group first. Each group is preceded by a continuation bit (1 = another group follows).

| Bits | Value |
|---|---|
| `0 0000000` | 1 |
| `0 1111111` | 128 |
| `1 0000001  0 0000000` | 129 |

## 4. Ops

The header's window picks one of two layouts; only the short LZ split and `110` differ.

| Window (header byte 5) | Layout | Short LZ: distance bits / length bits | `110` | Pairs |
|---|---|---|---|---|
| 256 B (8) | near | 8 / 6: distance 1..256, length 4..67 | pair slot 32..63 | 64 |
| 512 B (9) | near | 9 / 5: distance 1..512, length 4..35 | pair slot 32..63 | 64 |
| 1024 B (10) | near | 10 / 4: distance 1..1024, length 4..19 | pair slot 32..63 | 64 |
| 2048 B (11) | far | 9 / 5: distance 1..512, length 4..35 | long LZ | 32 |

| Bits | Op | Fields | Output | Bytes |
|---|---|---|---|---|
| `000` | Relative LZ | Δ (8, signed −128..127, not 0), count | `count` bytes copied at distance `lastDist + Δ` | 2+ |
| `001` | RAW | count, then count × 8-bit bytes | the bytes as given | 1 + n |
| `010` | LRU stream | count, then count × 4-bit index | `abs[i]` each | 1 + n/2 |
| `011` | Pair slot | slot (5) | `pairs[slot].length` bytes at `pairs[slot].distance` (slots 0..31) | **1** |
| `10` | Short LZ | 14 bits: distance − 1 (D bits), length − 4 (14 − D bits) | see the layout table | **2** |
| `110` near | Pair slot, high | slot − 32 (5) | `pairs[32 + slot]` (slots 32..63) | **1** |
| `110` far | Long LZ | distance as a **count** (section 3), length as a VLQ | `out[n − dist]`, length times | 2–4 |
| `111` | Continue | count | `count` bytes at distance `lastDist` | **1+** |

Long LZ size: distance 1..16 fits the count's first group, so `110 0dddd` + 1 length byte = 2 bytes; distance 17..2048 = 3 bytes (length up to 128). There is no run-length op (version 2's `110` count ≥ 2): a run is one literal and LZ at distance 1.

Details:

- **LZ copy:** output `out[n − dist]` and repeat, with `n` growing as you go. A distance smaller than the length repeats a pattern (`dist = 1` copies the last byte).
- **The cache changes while a stream runs.** Each index is looked up in `abs` **as it is at that moment**.
- **Byte alignment** needs an even count in an LRU stream; decoders accept odd counts, encoders must not write them.
- **Errors:** a distance of 0, larger than `n` or larger than the header's window; a relative or continue op while `lastDist` is 0; Δ = 0; a slot past the end of `pairs`; an LRU index past the end of `abs`; an op that outputs more than its block (section 7).

## 5. End of stream

The bitstream has no end marker. The container (section 7) gives every block's output length; an op that would produce more than that is an error.

## 6. Worked examples

Each line is one block payload in hex and what it decodes to, starting from empty state, in a **1024 B window** stream (near layout: short LZ 10 / 4 bits) unless noted. All were checked with `tools/px1log.py`.

| Hex | Ops | Decodes to |
|---|---|---|
| `21 48 69` | RAW count 2 (`001 0 0001`), `H`, `i` | `Hi` |
| `20 41 80 00` | RAW `A`; short LZ distance 1 length 4 (`10 0000000000 0000`) | `AAAAA` |
| `21 61 62 80 10` | RAW `ab`; short LZ distance 2 length 4 (`10 0000000001 0000`) | `ababab` |
| `20 41 41 00` | RAW `A`; LRU stream count 2 (`010 0 0001`), indexes `0000 0000` | `AAA` |
| `25 48 50 20 39 30 3b 80 50 20 31 e0` | RAW `HP 90;`; short LZ distance 6 length 4 (`HP 9`); RAW `1`; continue count 1 (`111 0 0000`, the `;` at distance 6) | `HP 90;HP 91;` |
| … then `61 20 32 e0` | pair slot 1 (`011 00001` = distance 6, length 4: `HP 9`); RAW `2`; continue count 1 | `HP 90;HP 91;HP 92;` |
| `21 61 62 80 20` (2048 B window) | RAW `ab`; short LZ distance 2 length 4 in the far layout's 9 / 5 split (`10 000000001 00000`) | `ababab` |
| `d4 57 27` (2048 B window, after 600 bytes) | long LZ (`110 1 0100`, `0 1010111` = distance 600; VLQ `0 0100111` = length 40) | 40 bytes copied from 600 back |

In the pair-slot line the pair list is `[(6, 1), (6, 4)]` after the first continue, so slot 1 repeats the earlier 4-byte copy in one byte. In the near layout `110 sssss` does the same for slots 32..63, once 33 or more different pairs have been used.

## 7. Minespclone stream container (`.px1` logs, `/files` transfers)

It wraps PX1 so a stream can be written in pieces, flushed at any time and survive a cut-off tail.

```
"PX1L"  0x03  W              6-byte header: magic, version 3, W = log2(window), 8..11 (also picks the op layout)
block*                        any number of blocks
```

W is the encoder's history window: 8 = 256 B, 9 = 512 B, 10 = 1024 B (default), 11 = 2048 B. A decoder refuses any other value and any LZ distance larger than the window in the header. The firmware, `/files` page and `tools/px1log.py` decoders keep a 2048 B ring, so they read every window. Device logs use the window set in Log storage > PX1 window (since V63dg); `/files` uploads and downloads use 1024 B. The encoder's match-finder table (256 / 512 / 1024 B, Log storage > PX1 table since V63dh; both can be Auto since V63di; Scan since V63dj searches the whole window with no table) changes only how well it compresses, never the format.

Each block:

| Field | Bits | Meaning |
|---|---|---|
| magic | 4 | `0xA` |
| raw length − 1 | 9 | bytes this block outputs (1–512) |
| payload bytes | 11 | bytes of PX1 ops that follow (0–2047) |
| payload | 8 × payload bytes | ops producing exactly that many bytes |

The 24-bit block header is big-endian (MSB first, like the ops).

Rules:

- Decoder state (history, `abs`, `lastDist`, `pairs`) **carries over** from block to block, so a block can only be decoded after the ones before it.
- An op never spans two blocks.
- LZ distances stay within the window announced in the header.
- A block whose header or payload is incomplete at the end of the data is a torn tail: everything before it is valid.
- A header with any other version is refused (version 1 and 2 files, from before V63do, included).
- There is no checksum; the transport (TCP, or LittleFS) is trusted, and `/files` uploads also check the final size.

### What the Minespclone encoder does

`px1.h` and the identical JavaScript port (1024 B window, near layout): 256-byte blocks, a 128 × 4-way hash of 3-byte prefixes (16-bit positions; the log writer may use another table or the full-window Scan), lazy matching, minimum gain 8 bits, and at each position the cheapest of LZ (near: short, a longer match cut to the short op's longest length and continued; far: short when it fits, else long), continue, relative (Δ −8..8 only) and pair slots. Literals go out as RAW, or as an LRU stream for an even run of 4+ bytes that are all in the cache. A block whose ops would exceed 260 bytes is re-sent as one RAW op with the encoder state rolled back.

## 8. Known gaps in the spec

- **Count in long form:** `1 0000  0 0000000` also decodes to 1 (any count can carry leading zero groups). Encoders only use the shortest form.
- **No checksum** (section 7).

## 9. PX2 and version 1 (lab only)

Version 1 (V63bk–V63cq) had delta forms of every op, adaptive LRU streams and 6-bit count groups; the PX2 experiments (16-bit symbols for RGB565 frames) are built on it. Both live on only in `tools/px_lab` (`px1_v1.h`, `px1_encoder.py`, `px1_decoder.py`). No Minespclone build reads or writes them.

## 10. How version 2 was chosen (V63co–V63cr lab)

Version 2 ("PX1-K", the owner's opcode layout) was built and measured in `tools/px_lab` before it replaced version 1 in V63cr: `px1_k_gen.py` generates `px1k.h` (encoder **and** decoder) from the frozen v1 codec `px1_v1.h`, and `px1_k_bench.cpp` checks that every capture decodes back exactly. Design rules from the owner: no predefined dictionary or tables shared by encoder and decoder (every stream decodes with nothing but the decoder), and no compatibility with version 1 (no legacy data to read).

### Why

- PX1 was designed with byte-aligned ops in mind, but v1 breaks alignment in three places: 7-bit count extension groups, 4-bit LRU streams with an odd count, and the adaptive groups.
- The log encoder uses only three of the eight opcodes (`001`, `010`, `110`). Logs never use single LRU, the adaptive streams or the delta forms.
- A v1 LZ token costs about 30 bits, and repeated log lines mostly reuse a distance seen a moment ago.

### Differences from version 1

- Count extension groups are 1 + 7 bits (were 1 + 6), so every op is a whole number of bytes.
- New: short LZ (`10`), continue (`111`), relative LZ (`000`), pair slots (`011`), with the `lastDist` and `pairs` state (about 132 B on each side).
- Dropped: single LRU, adaptive LRU streams and every delta form (delta stream, delta RLE, delta LZ). The log encoder never used them.

### Measured (21 captures, 2,873,283 B of text, round trips exact)

| Setup | 1 KB encoder window | 512 B window |
|---|---|---|
| v1 (today) | 20.01% | 23.06% |
| + short LZ `10` | 17.45% | 19.87% |
| + continue `111` | 15.64% | 18.47% |
| + relative `000` (Δ6, bit-packed) | 15.33% | 18.22% |
| + 16 pair slots (`011` + 4, bit-packed) | 14.64% | 17.73% |
| + 32 pair slots (`011` + 5, bit-packed) | 14.58% | 17.66% |
| **Aligned** (as in the map above) | **14.65%** | **17.79%** |

- Alignment costs 0.07% (1 KB window) or 0.13% (512 B window).
- **512 B window + PX1-K aligned (17.79%) beats v1 at 1 KB (20.01%) with 512 B less encoder RAM.**
- Op mix, aligned, 1 KB window: 30,409 short, 15,952 continue, 12,652 slot, 5,485 long, 4,980 relative, 235 RLE.
- Pair slots: 8 slots already give 14.73% (bit-packed); 32 only pays for the 1-byte token.

### Device cost (host sizes; not measured on hardware)

- Encoder and decoder each gain the ~132 B state above.
- Decoding: with whole-byte ops the decoder can read one byte, switch on its top bits and take fields from whole bytes, instead of v1's bit-by-bit `readBit()`. Expected to be much faster on the ESP8266; not measured.
- Encoding: host timings are too noisy to compare. The lab tries every relative Δ (255) and every pair slot at each position; a device encoder should try only a few Δ around the last distance.
- V63cr device encoders try relative distances −8..8 only (`PX1_REL_SEARCH`): 14.77% instead of 14.65%, at about half the encode time of the full search. Encoder 2,480 B + 263 B block buffer; decoder 1,232 B.

### Other ideas measured (V63cn–V63co)

- **Persistent dictionary** (V63cn): 1.6 KB of flash, held-out logs 22.9% → 20.2%. Parked by the owner; could stack with PX1-K.
- **Two repeat slots with an 8–9 bit token** (V63co, size-only): 15.62%. PX1-K's continue + pair slots do better.
- **Sequence tokens** (literal count inside each match token, V63co): no gain once repeat distances exist.
- **Patch then resume** (~2% estimated): continue after the changed byte does the same job.
- **Delta at distance** (literals coded against the byte at the last distance): not a win.

Reproduce: see `tools/px_lab/README.md` (PX1-K section).

## 11. How version 3 was chosen (V63dm–V63do lab)

Measured on the same 21 captures (2,873,283 B), `px1.h` with only the op changes, every output decoded back. % of the text:

| Window, table | v2 | v3 |
|---|---|---|
| 256, Scan | 30.15 | 29.70 |
| 512, Scan | 17.56 | 17.29 |
| 1024, Scan | 14.33 | 13.89 |
| 1024, 1024 B table (default) | 14.77 | 14.43 |
| 2048, Scan | 12.73 | 12.18 |
| 2048, 1024 B table | 13.35 | 13.08 |

Steps (owner's ideas, each measured):

- **RLE is LZ at distance 1** ("110 is just LZ at 0"): dropping it frees `110`. Long LZ with the distance in count form (3 bytes up to 2048 instead of 4): −1.4 to −4.3% of the output.
- **Tiny 1-byte LZ in `110`** (every split of 5 bits between distance and length, minimum length 2 or 3): at best −0.5%, and it pushes long LZ back to 4 bytes behind an escape. Not taken.
- **Long LZ length first** (`110qllll qddddddd`): better than v2, worse than distance first (long matches average 29–32 bytes at distance 513–2048).
- **Short LZ splits** (all 13 from 1/13 to 13/1, with long LZ): 9/5 best. Without long LZ, a split matching the window (distance bits = log2(window)) is within 0.03–0.2 points of both, since continue extends a short match to any length.
- **Uses for the freed `110`** with the window-matched split: nothing, RLE, tiny LZ, long LZ, 32 more pair slots. More pair slots were best up to 1024 B (pair slots already covered over half the text at 1 byte each); long LZ stays best at 2048 B, where the short op's length would drop to 3 bits. Hence two layouts, picked by the window already in the header.
- **Distances in 4-byte steps** (V63dm, `tools/px_lab/px1_4n_gen.py`): logs repeat at any byte offset; 20–100% bigger. Not taken.

Cost: 64 pairs are +128 B on each side (the firmware always reserves 64); encoding with the hashed table is about 17% slower on the host (twice the pair checks), with Scan about 4%; decoding is unchanged.

