# SSD1306 Menu UI Foundation

## Recovered milestone timestamps

- **V61d — 2026-12-02 16:55:06** — ZIP timestamp from `device_ui.h` in `Minespclone_ssd1306_menu_ui_patch.zip` (timezone unspecified).
- **V61e — 2026-12-02 17:09:24** — ZIP timestamp from `device_oled_transport.h` in `Minespclone_ssd1306_adafruit_backend_patch.zip` (timezone unspecified).

These are source-file modification timestamps preserved in the patch archives, used as historical fallbacks; they are not independently confirmed release times.


This document records the first UI-focused step toward the 128x64 SSD1306 display target. Its V61d/V61e notes are historical; the V61p sections below describe the current font renderer and LovyanGFX backend.

## Display contract

- Resolution: **128x64**
- Pixel format: **1-bit monochrome**
- Framebuffer: **1024 bytes**, SSD1306 page-major layout (`x + (y >> 3) * 128`, bit `y & 7`)
- Physical yellow band: rows **0-15**
- Physical blue band: rows **16-63**

## Menu layout

| Rows | Content |
|---|---|
| 0-14 | Current page title in the HUD |
| 15 | HUD/menu separator |
| 16-27 | First visible menu item |
| 28-39 | Second visible menu item |
| 40 | Menu/info separator |
| 41-53 | Spacing / first information row |
| 54-63 | Second information row |

The renderer now uses the project variable-width `font_kouzuNx7` through `fonts.h`. Exactly two menu entries are visible at a time. The selected entry is inverted (lit blue-band background with dark glyphs); the other entry uses lit glyphs on the unlit background. The information rows are contextual and do not participate in menu selection.

## Integration in this stage

- `device_oled_menu.h` provides a portable 1-bit canvas and menu renderer.
- `device_ui.h` maps all existing menu pages into the compact layout.
- Existing `handleMenuAction()` and `updateMenuInput()` remain unchanged.
- The current ST7735 is used to preview the physical yellow/blue band appearance, so the UI can be tuned before connecting an SSD1306.
- Historical V61d preview behavior; superseded by V61o/V61p, where the ST7735 has its own menu renderer and the preview flag remains disabled by default.

## Not included yet

- Physical OLED validation
- OLED gameplay framebuffer conversion and refresh timing
- Physical validation of the configurable board-specific SSD1306 pin configuration

## Test

```sh
g++ -std=c++11 -Wall -Wextra -Werror tests/cpp/oled_menu_test.cpp -o oled_menu_test
./oled_menu_test
g++ -std=c++11 -Wall -Wextra -Werror tests/cpp/oled_transport_test.cpp -o oled_transport_test
./oled_transport_test
```

The host tests check the 128x64 layout, fixed separators, selected-row inversion, visible two-item window, scrolling, information-row drawing, direct framebuffer binding, page-major writes and no-copy rendering.


## LovyanGFX SSD1306 panel backend (V61p)

The optional firmware backend uses LovyanGFX `Panel_SSD1306` with `Bus_I2C`. The panel subclass exposes its protected 1-bit framebuffer to `OledMenuCanvas`, so the portable page-major renderer writes directly into the driver's own 1,024-byte buffer. A dirty menu redraw calls `oled.display()` once; there is no second framebuffer or frame copy. The backend is selected with `MINESPCLONE_SSD1306_MENU=1` and has compile-time configurable I2C pins, address, and bus frequency.

On ESP8266 the default I2C pins are GPIO12 (D6) for SDA and GPIO2 (D4) for SCL, avoiding the ST7735's GPIO4 CS and GPIO5 DC. GPIO2 must remain pulled high during boot. ESP32 defaults are GPIO21/22. `MINESPCLONE_SSD1306_MENU_ONLY=1` disables ST7735 initialization and limits the OLED to splash/menu UI; gameplay still targets the ST7735 path and is blocked in this mode. The default `MENU_ONLY` setting remains 0.

The V61p native panel-buffer test checks direct binding, page-major framebuffer updates, and no-copy rendering. It does not replace physical I2C validation or an ESP8266 Arduino target build.
