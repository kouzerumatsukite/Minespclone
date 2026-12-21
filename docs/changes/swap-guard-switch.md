---
title: Swap Guard as its own Chunk Loading switch
summary: Settings > Engine > Chunk Loading gets a Swap Guard row (and the render lab Chunk inspector a Swap guard button) for the load / drop swap guard that came with Prefetch Pause; Prefetch Pause keeps only the 1..2 s pause before the view cone loads back what was dropped. Saved at settings byte +35, on by default. Host tests; not compiled for the ESP8266, not flashed.
---
The owner asked for the swap guard as its own option after finding that the swapping in their render lab log came
from the HDDA diagnostic (PR 88), not from the engine.

- `RES_F_SWAP` (32) in `residency.h`: a slot loaded in the last 8..16 frames is only the protection bubble's to
  evict (`evictForLoad`), and ray demand skips a cell evicted in the same streaming tick.
- `RES_F_COOLDOWN` (Prefetch Pause) keeps the view cone and the rest from loading back for 1..2 s what a full pool
  dropped (the window bitmap).
- Settings: the five V64i switches stay at +25 (`RES_F_BYTE25`); Swap Guard has byte +35, `0x70 | on`, erased = on;
  `CONFIG_EEPROM_BYTES` is +36.
- Menu: Chunk Loading now has 9 rows. Since V63ia a long page is drawn as an 8-row window around the cursor, so the
  `MENU_ITEMS` check allows up to 16 rows (was 8).
- Render lab: a Swap guard button (`labResFeatures` bit 7); the Prefetch pause button's tooltip says what it still does.

Host benchmark, `residency_path_test`, the 20-slot path (28 slots): turn holes per frame 285.8 with Swap Guard on,
248.3 off (fills in 960 / 880 ms); the big-window play line (15 columns, 100 slots, rays 120) with Prefetch Pause and
Swap Guard both on still has fewer evictions than with both off (970 against 1004).

## Validation
- host tests: `bash tests/ui/run.sh` (menu goldens: the 9-row Chunk Loading page and its texts; `residency_path_test`
  runs the 20-slot path with Swap Guard off too), `chunk_inspector_test.js` (8 buttons, bit 7 flips Swap guard)
- firmware: not compiled for the ESP8266 here, not flashed
