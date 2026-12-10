# V63dm — PX1-4n Lab
**Timestamp:** 2026-12-10 17:32 WITA (UTC+08:00)
The owner asked for a branch copy of the encoder where every PX1 distance is a multiple of 4 (short LZ then reaches 2048 B, and the scan tries a quarter of the distances).
- `tools/px_lab/px1_4n_gen.py` generates `tools/px_lab/px1_4n.h` (namespace `px1n`, stream version 3) from the firmware's `px1.h`: short LZ field d/4 − 1, long LZ VLQ of d/4, relative LZ in 4-byte steps (encoder ±8 steps), `lenAt` refuses d % 4 ≠ 0, the hash table is keyed by (prefix, position mod 4), Scan steps by 4, word scan off. Decoder changed to match. Firmware untouched.
- `tools/px_lab/px1_4n_bench.cpp`: firmware codec vs 4n on the 21 captures at every window × table, every output decoded back (all exact).
- Result, % of the text, any distance → 4n: Scan 30.15 → 42.47 (256), 17.56 → 34.92 (512), 14.33 → 27.21 (1024), 12.73 → 20.28 (2048); 1024 B table at 1024: 14.77 → 28.52. Logs repeat at arbitrary byte offsets, so only about one repeat in four is 4n away; the longer short-LZ reach does not make up for it, and host encode time does not drop (fewer matches leave more positions to scan). Not adopted; table in `tools/px_lab/README.md`.
- `firmware_version.h` bumped to V63dm per the per-version rule; firmware code unchanged.
- Validation: lab bench (round trips exact) + `tests/ui/run.sh` rc=0.
