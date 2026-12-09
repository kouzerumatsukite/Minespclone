# V63by — blinking caret

**Timestamp:** 2026-12-09 22:49 WITA (UTC+08:00)

| | TFT | OLED |
|---|---|---|
| Colour | white | lit |
| Size | 1x9 px, y 32–40 | 1x9 px, rows 16–24 (2 px above the text) |
| Position | gap column before the character at the cursor | same |
| Blink redraw | caret column only | whole canvas |

Blink: 500 ms on / 500 ms off from `wifi_caret_t0`; `wifiCaretRestart()` on every keyboard action and when the keyboard opens. Text is never moved for the caret.
