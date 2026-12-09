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
