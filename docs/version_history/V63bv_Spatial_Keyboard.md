# V63bv — spatial keyboard navigation (TFT and OLED)

**Timestamp:** 2026-12-09 22:15 WITA (UTC+08:00)

Origin: a V63k-era branch (owner's zip "Minespclone-Spatial-Keyboard-Navigation", `docs/WIFI_KEYBOARD_SPATIAL_NAVIGATION.md`, `device_ui_keyboard_renderer.h` with `KEY_MAP` + `navigate()`). It was not part of the V63n merge, so later builds never had it.

## Shared logical layout (both displays)
| Row | Keys |
|---|---|
| 4 | SHOW/HIDE (beside the password field) |
| 0 | 10 characters (7 on SYM) |
| 1 | 9 characters |
| 2 | shift (col 0), 7 characters (cols 1–7; none on SYM), DEL (col 8) |
| 3 | ?123/abc (0), SPACE (1), BACK (2), DONE/JOIN (3) |

## Navigation rule (`keyboard_nav.h`)
- Up/down: among shown keys whose centre lies in that direction, minimise forward² + 4·sideways²; on a tie keep the column.
- Left/right: same, restricted to keys in the same visual row band (never drops to another row).
- No wrap-around. Hidden keys (shorter SYM rows) are skipped; after a page switch the selection snaps left to a shown key.

## Tables
`kbnav::TFT_KEYS` (ST7735, 11×14 keys, 12 px pitch) and `kbnav::OLED_KEYS` (SSD1306, 10×9 keys, 11 px pitch), 33 entries each, 6 B per entry in PROGMEM, read with `pgm_read_byte`.

## TFT fixes
DEL row, bottom-row order, selectable SHOW, "abc" label on 123/SYM, SYM rows matching the handler. See the changelog.
