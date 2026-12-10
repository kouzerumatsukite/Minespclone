# V63dy — Bayer 4x2 Revised
**Timestamp:** 2026-12-11 06:42 WITA (UTC+08:00)
The owner checked V63dx's order and replaced it: `1 5 7 3 / 7 3 1 5` for HDDA and the plane renderers, `1 7 / 5 3 / 7 1 / 3 5` (the transpose) for V-Sweep.
- `device_oled_screens.h`: `bayer42Value` returns the rank itself (packed `0x51373751`). The ranks are thresholds in eighths: a cell turns on once the tone passes rank/8 (`t * 8 > rank * 255`). So the 1s light at 1/8, the 3s at 3/8, the 5s at 5/8 and the 7s at 7/8, and a tile shows 0, 2, 4, 6 or 8 dots (5 levels, switch points centred between them). White is solid: rank 7 turns on at tone 224, below the gamma's top tone 254.
- `tests/cpp/bayer42_test.cpp`: the new matrices cell by cell; for all 256 grey levels the lit cells are exactly the ranks ≤ an odd R (even dot counts only, never decreasing), at tile offsets too; black 0, white 8; all 5 levels occur. Grey inputs per dot count 0/2/4/6/8: 56 / 68 / 52 / 48 / 32 (uneven because of the shared mild gamma in front of every dither mode).
- Host gameplay render: 4x2 Bayer lights 2,762 (HDDA) and 2,772 (V-Sweep) of 6,144 body pixels (4x4 Bayer 2,857).
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP.
