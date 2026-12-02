# SSD1306 Menu UI Foundation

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

- SSD1306 I2C initialization / transfer driver
- Physical OLED validation
- OLED gameplay framebuffer conversion and refresh timing
- Final SSD1306 pin configuration

## Test

```sh
g++ -std=c++11 -Wall -Wextra -Werror tests/cpp/oled_menu_test.cpp -o oled_menu_test
./oled_menu_test
```

The host test checks the 128x64 layout, fixed separators, selected-row inversion, visible two-item window, scrolling and information-row drawing.
