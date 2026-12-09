# V63bw — keyboard layout table

**Timestamp:** 2026-12-09 22:27 WITA (UTC+08:00)

## One table
`firmware/minespclone/keyboard_layout.h`:

```cpp
struct Key { uint8_t x, w, line, kind, index; };   // index for CHAR = character row << 4 | column
static const Key KEYS[] PROGMEM = { ... 33 keys ... };
struct Lines { uint8_t y[5], h[5]; };
static const Lines TFT_LINES  = {{30, 48, 64, 80, 98}, {14, 14, 14, 14, 14}};
static const Lines OLED_LINES = {{16, 27, 36, 45, 54}, {9, 9, 9, 9, 10}};
```

Line 0 is beside the password field (SHOW/HIDE), lines 1–4 the key block. Key order is the selection index (0 = q).

## Who reads it
| Part | Uses |
|---|---|
| TFT renderer (`device_ui_keyboard_renderer.h`) | KEYS + TFT_LINES + ROWS, colours by kind |
| OLED renderer (`device_oled_screens.h`) | KEYS + OLED_LINES + ROWS, 1-bit cells |
| Handler (`wifiManagerKeyboardAction`) | kind of the selected key, ROWS for characters |
| Navigation (`kb::navigate`) | x, width, line order; page decides which character keys exist |

## Redesigning
Move or resize keys by editing `KEYS`; move a band by editing the line tables; add a key by adding an entry with an existing kind. `tests/cpp/keyboard_layout_test.cpp` then checks reachability, overlap, 128 px fit, highlight rectangles on both displays and that labels match what is typed.

## Navigation rule
Up/down: nearest line in that direction with a key on this page, then nearest x (tie keeps the character column). Left/right: nearest key on the same line. No wrap-around.
