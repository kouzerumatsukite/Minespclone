# V63do — PX1 Version 3
**Timestamp:** 2026-12-10 19:59 WITA (UTC+08:00)
From the owner's op-by-op session (RLE as LZ at distance 1, tiny `110` ops, long LZ length-first, every short-LZ split, short LZ without long LZ, uses for the freed `110`), the owner chose the hybrid: the stream's window (header byte 5, already there) selects the layout, so nothing is added to the stream.
- **Near layout** (window 256 / 512 / 1024 B): short LZ `10` + 14 bits split as log2(window) distance bits / the rest length (8/6, 9/5, 10/4); `110sssss` = pair slots 32..63; 64 pairs. No long LZ: a longer match is cut to the short op's longest length and continue (`111`) carries it on.
- **Far layout** (2048 B): short LZ 9/5; `110` = long LZ, distance in count form (`110qdddd qddddddd`) then VLQ length: 2 bytes up to distance 16, 3 up to 2048 (was 4); 32 pairs.
- **No RLE** in either: a run is a literal and LZ at distance 1.
- Result on the 21 captures, % of the text, v2 → v3: 256 Scan 30.15 → 29.70; 512 Scan 17.56 → 17.29; 1024 Scan 14.33 → 13.89; **1024 + 1024 B table (default) 14.77 → 14.43**; 2048 Scan 12.73 → 12.18; 2048 + 1024 B table 13.35 → 13.08. All outputs decoded back exactly.
- Cost: +128 B in the log writer and in each decoder (64 pairs; the firmware always reserves 64); host encode +17% with the hashed table, +4% with Scan; decode unchanged.
- `px1.h`: `VERSION 3`, `Layout::forWindow`, `PairList` with a runtime capacity, `EncoderCore::usableLen` / member `shortOk` / `lzCost`, decoder layout from the header. RLE kind removed from the encoder and decoder.
- `/files` page JS: `px1Layout`, decoder for both layouts, encoder ported to the near layout (1024 B), still byte-identical to `px1::Encoder` (`sample_cpp.px1` regenerated with the C++ encoder; `page_test.js` checks it). `tools/px1log.py`: both layouts.
- Old logs: a version 1 or 2 `.px1` shows "Old PX1 log (format before V63do): not readable. Delete it in /files." (now a flash string); `px1log.py` and the page refuse it with a message.
- `LOG_PX1_PERCENT` (Auto's choice and the menu hints) re-measured for version 3.
- Lab: `tools/px_lab/px1_v2.h` is a frozen copy of the version 2 codec; `px1_4n_gen.py` and `px1_4n_bench.cpp` now build on it (results unchanged).
- `docs/PX1_SPEC.md`: rewritten for version 3 (layout table, ops, worked examples re-checked with `px1log.py` for both layouts, section 11 with the lab history).
- Tests: `px1_codec_test` refuses version 2 as well as 1, writes a stream per window; `run.sh` decodes all four (both layouts) with Python and JS and compares; `px1_window_js_test.js` also checks the version-2 refusal; `log_limit_test` updated for the new note and percentages. Goldens: writer +128 B, new percentages in the hints.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Firmware compile and hardware not run. **Download any version 2 `.px1` logs you want before flashing.**
