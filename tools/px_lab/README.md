# PX codec lab (Python prototypes)

Reference code from the PX1/PX2 experiments (2026-12-08/09). The firmware and the /files page use their own ports
(`firmware/minespclone/px1.h`, the script in `device_files.h`); these files are for trying ideas on the PC.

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
