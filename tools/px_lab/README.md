# PX codec lab (Python prototypes)

Reference code from the PX1/PX2 experiments (2026-12-08/09). The firmware and the /files page use their own ports
(`firmware/minespclone/src/log/px1.h`, the script in `device_files.h`); these files are for trying ideas on the PC.

| File | What |
|---|---|
| `px1_decoder.py` | The owner's PX1 decoder, with the `_initial_byte` fix and a `prefill` option (caches start as 0..15). |
| `px1_encoder.py` | Greedy PX1 encoder: RAW, absolute/delta LRU singles, fixed and adaptive LRU streams, RLE and LZ (absolute and delta), `prefill`. |
| `px_codec_enc.py` / `px_codec_dec.py` | Same with `symbol_bits=8` (PX1, byte-identical to `px1_encoder.py`) or `symbol_bits=16` (PX2: little-endian 16-bit words, e.g. RGB565). |

Quick use (from this folder):

    python3 -c "import px_codec_enc as E, px_codec_dec as D; d=open('frame.rgb565','rb').read(); p=E.encode(d, symbol_bits=16, chain=8); assert D.PX1Decoder(symbol_bits=16).decode(p, len(d))==d; print(len(d), '->', len(p))"

Measured (host): RGB565 128x112 frames 12–26% with PX2 vs 15–33% PX1 and 7–14% gzip -9; LZ tokens are ~76% of PX2's
bits there, so cheaper LZ lengths and a repeat-distance cache are the next things to try. Session logs: the firmware
encoder reaches 19.9% on 19 serial captures (`tools/px1_bench.sh`).

## Experiments (2026-12-09), both change the bitstream and default to off

- `rep=N` (`rep_shared=`): repeat-distance cache. Every LZ escape gets a flag bit: 0 = new VLQ distance, 1 = repeat
  `log2(N)` index into a move-to-front list of recent distances (one list for absolute and one for delta LZ, or shared).
  Result on 4 RGB565 frames (PX2, chain 8): rep 1/2/4/4-shared/8 = +2.2/+1.4/+0.8/+1.1/+0.0% vs off. Rendered frames
  reuse few distances (2–13% hits). On a 20 KB log (PX1): rep 4 = −1.7%.
- `short_len=True`: LZ length written like a stream count (`1+4` bits, then `1+6` per group) instead of the 8-bit VLQ.
  RGB565 (PX2): −8.7% (23,508 → 21,453 B); 20 KB log (PX1): −1.4%; log with rep 4 too: −3.1%.

Decoders take the same options: `PX1Decoder(symbol_bits=16, rep=4, short_len=True)`.

## Persistent dictionary for PX1 logs (V63cn experiment)

- `px1_dict_build.py OUT.bin BUDGET files...` picks the text fragments between numbers that repeat most across log lines.
- `px1_dict_gen.py` generates `px1dict.h` from `firmware/minespclone/src/log/px1.h`: LZ distances above the 1 KB window point
  into the dictionary (`dist = WINDOW + (dictLen - pos)`). The firmware header is not changed.
- `px1_dict_bench.cpp`: same as `tools/px1_window_bench.cpp` with `PXD_DICT=dict.bin`.
- `log_dict_v63cn.bin`: 1,659 B, 78 fragments, built from 11 of the 21 captures (every other file by name).

Build and run (from the project root):
```
python3 tools/px_lab/px1_dict_gen.py
g++ -std=c++17 -O2 -DPX1_ENC_WINDOW=512 -Itools/px_lab tools/px_lab/px1_dict_bench.cpp -o /tmp/pxd512
PXD_DICT=tools/px_lab/log_dict_v63cn.bin /tmp/pxd512 test_logs...
```
Results on the 10 held-out captures (1,293,284 B): see docs/CHANGELOG.md, V63cn.

## PX1 v2 token experiment (V63co, size-only)

- `px1_v2_gen.py` generates `px1v2lab.h` from `firmware/minespclone/src/log/px1.h`, adding candidate tokens behind switches:
  `V2_SHORT=1` short LZ (`011`, 18 bits), `V2_REP=0|1|2` repeat-distance slots (`111`, 8–9 bits), `V2_SEQ=1` 2-bit
  literal count in every LZ token (up to 3 RAW literals inline).
- `px1_v2_bench.cpp`: same as `tools/px1_window_bench.cpp`, but **size-only** (no decoder for the new tokens; round
  trips are not checked). Prints the match mix and the literals carried inside tokens.

Build and run (from the project root):
```
python3 tools/px_lab/px1_v2_gen.py
g++ -std=c++17 -O2 -DV2_SHORT=1 -DV2_REP=2 -DV2_SEQ=0 -Itools/px_lab tools/px_lab/px1_v2_bench.cpp -o /tmp/pxv2
/tmp/pxv2 test_logs...
```
Results: docs/PX1_SPEC.md section 10 (best of that lab: short LZ + 2 slots, 15.62% vs 20.01% for v1).

## PX1-K (V63cp, owner's opcode layout, round trips checked)

- `px1_k_gen.py` generates `px1k.h` from `firmware/minespclone/src/log/px1.h`, patching the encoder **and** the decoder:
  `10` short LZ, `111` continue, `000` relative distance, `011` pair slots. Switches: `K_SHORT`, `K_CONT`, `K_REL`
  (default 1), `K_SLOT_BITS` (0 = off, up to 5), `K_ALIGN` (1 = every op a whole number of bytes; use with
  `K_SLOT_BITS=5`).
- `px1_k_bench.cpp`: same as `tools/px1_window_bench.cpp` with a full round trip of every capture, plus the op mix
  and the misaligned-op count.

Build and run (from the project root):
```
python3 tools/px_lab/px1_k_gen.py
g++ -std=c++17 -O2 -DK_SLOT_BITS=5 -DK_ALIGN=1 -DPX1_ENC_WINDOW=512 -Itools/px_lab tools/px_lab/px1_k_bench.cpp -o /tmp/pxk
/tmp/pxk test_logs...
```
Results: docs/PX1_SPEC.md section 10. Since V63cr this layout (aligned, relative search ±8) is the firmware format.

## Base codec for the generators (V63cr)

The firmware's `px1.h` is format version 2 (PX1-K) since V63cr. The generators above (`px1_v2_gen.py`,
`px1_dict_gen.py`, `px1_k_gen.py`) patch `px1_v1.h`, a frozen copy of the version 1 firmware codec, so every lab
result stays reproducible.

## PX1-4n branch (V63dm): every LZ distance a multiple of 4

- `px1_4n_gen.py` generates `px1_4n.h` (namespace `px1n`, stream version 3 of the lab, not the firmware's version 3) from
  `px1_v2.h` (V63do: frozen copy of the version 2 firmware codec):
  short LZ holds d/4 - 1 (reaches 2048 B), long LZ d/4, relative LZ in 4-byte steps, hash keyed by position mod 4,
  Scan tries every 4th distance. The firmware is not changed.
- `px1_4n_bench.cpp`: firmware codec against the 4n branch on the same captures, every 4n output decoded back.

```
python3 tools/px_lab/px1_4n_gen.py
g++ -std=gnu++17 -O2 -Itools/px_lab tools/px_lab/px1_4n_bench.cpp -o /tmp/px4n && /tmp/px4n captures...
```

Result on the 21 captures (2,873,283 B), % of the text, any distance → 4n:

| Window | Scan | 256 B table | 512 B table | 1024 B table |
|---|---|---|---|---|
| 256 | 30.15 → 42.47 | 31.54 → 42.98 | 30.84 → 42.64 | 30.24 → 42.50 |
| 512 | 17.56 → 34.92 | 20.23 → 37.98 | 18.60 → 35.92 | 17.88 → 35.22 |
| 1024 | 14.33 → 27.21 | 18.55 → 36.55 | 15.64 → 30.66 | 14.77 → 28.52 |
| 2048 | 12.73 → 20.28 | 17.85 → 36.54 | 14.34 → 29.14 | 13.35 → 24.63 |

Logs repeat at arbitrary byte offsets (line lengths vary), so only about one repeat in four sits a multiple of 4
away; the longer short-LZ reach does not make up for it. Host encode time does not drop either: fewer matches leave
more positions to scan. Not adopted.
