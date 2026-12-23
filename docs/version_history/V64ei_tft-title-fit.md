# V64ei — TFT menu title no longer cuts the last version letter

**Timestamp:** 2026-12-24 01:47 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Reported from a real ESP8266 + ST7789 photo (Arduino V64dr): the title showed "V64dı" because the clip right edge was SCREEN_W-30. The lane is now SCREEN_W - pageTextWidth - 6, and the main-menu double space collapses to one if the Nx8 title is still too wide.

## Validation
- host tests: see PR
- firmware compile: not run
- hardware: not flashed
