# SSD1306 Menu UI Foundation

## Recovered milestone timestamps

- **V61d — 2026-12-02 16:55:06** — ZIP timestamp from `device_ui.h` in `Minespclone_ssd1306_menu_ui_patch.zip` (timezone unspecified).
- **V61e — 2026-12-02 17:09:24** — ZIP timestamp from `device_oled_transport.h` in `Minespclone_ssd1306_adafruit_backend_patch.zip` (timezone unspecified).

These are source-file modification timestamps preserved in the patch archives, used as historical fallbacks; they are not independently confirmed release times.


This is the first UI-focused step toward the 128x64 SSD1306 display target. It adapts the existing device menu without changing its navigation or action logic.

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

The renderer uses a compact 5x7 uppercase font. Exactly two menu entries are visible at a time. The selected entry is inverted (lit blue-band background with dark glyphs); the other entry uses lit glyphs on the unlit background. The information rows are contextual and do not participate in menu selection.

## Integration in this stage

- `device_oled_menu.h` provides a portable 1-bit canvas and menu renderer.
- `device_ui.h` maps all existing menu pages into the compact layout.
- Existing `handleMenuAction()` and `updateMenuInput()` remain unchanged.
- The current ST7735 is used to preview the physical yellow/blue band appearance, so the UI can be tuned before connecting an SSD1306.
- Set `MINESPCLONE_OLED_MENU_PREVIEW` to `0` to restore the previous ST7735 menu renderer.

## Not included yet

- Physical OLED validation
- OLED gameplay framebuffer conversion and refresh timing
- Final board-specific SSD1306 pin configuration

## Test

```sh
g++ -std=c++11 -Wall -Wextra -Werror tests/cpp/oled_menu_test.cpp -o oled_menu_test
./oled_menu_test
g++ -std=c++11 -Wall -Wextra -Werror tests/cpp/oled_transport_test.cpp -o oled_transport_test
./oled_transport_test
```

The host tests check the 128x64 layout, fixed separators, selected-row inversion, visible two-item window, scrolling, information-row drawing, byte-for-byte transfer, direct framebuffer binding and one-flush behavior.


## Adafruit SSD1306 transport adapter

The optional firmware backend uses the maintained `Adafruit_SSD1306` I2C driver and its `Adafruit_GFX` dependency. `begin()` allocates the driver's 128x64 framebuffer and initializes the controller; the menu backend then copies the existing 1,024-byte page-major canvas into `getBuffer()` and calls `display()` once per dirty menu redraw. No custom SSD1306 command or I2C protocol code is introduced.

Enable with `MINESPCLONE_SSD1306_MENU=1`. The default `MINESPCLONE_SSD1306_MENU_ONLY=1` disables ST7735 initialization and intentionally limits this milestone to splash/menu UI; gameplay still targets the ST7735 framebuffer path and is blocked in this mode. I2C pins and address are compile-time configurable. The backend probes the configured I2C address before calling `begin()`, because Adafruit's `begin()` return value primarily indicates framebuffer allocation and should not be treated as an address-acknowledgement test.

Host transport test: `g++ -std=c++11 -Wall -Wextra -Werror tests/cpp/oled_transport_test.cpp -o oled_transport_test && ./oled_transport_test`. Physical I2C communication and target firmware compilation require the Adafruit libraries and hardware and are not covered by the host test.
