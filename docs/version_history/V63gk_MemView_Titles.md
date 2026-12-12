# V63gk — Memory view: page name as the title
**Timestamp:** 2026-12-12 18:12 WITA (UTC+08:00)
Owner's request: replace the "MEMORY VIEW" title with each page's own title.
- The title band (TFT header and OLED yellow band) now shows the current page in capitals: HEAP, WORLD POOL, LOG, DISPLAY, RENDER, FIRMWARE, with "n/6" on the right as before.
- The "< page >" caption row under the header is gone, because it repeated the title. The body takes its space: TFT body rows 21..113 (was 30..113), OLED rows 18..63 (was 26..63), so more rows fit before scrolling.
- The TFT hint line "</>: page  SEL: menu" stays.
- Validation: host tests `tests/ui/run.sh` rc=0 (golden snapshots unchanged; the Memory view is not in them). Previews rendered for all six pages on both displays. Not compiled for or run on hardware.
