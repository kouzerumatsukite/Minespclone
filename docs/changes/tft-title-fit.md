---
title: TFT menu title no longer cuts the last version letter
summary: The TFT menu title lane now ends just before the page counter (was a fixed 94 px), so 5-character versions like V64dr show fully; double spaces collapse if it still does not fit.
---
Reported from a real ESP8266 + ST7789 photo (Arduino V64dr): the title showed "V64dı" because the clip right edge was SCREEN_W-30. The lane is now SCREEN_W - pageTextWidth - 6, and the main-menu double space collapses to one if the Nx8 title is still too wide.

## Validation
- host tests: see PR
- firmware compile: not run
- hardware: not flashed
