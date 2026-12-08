# V63ah and V63ai - OLED screens, OLED gameplay, Display Settings

Timestamps and validation levels are in `docs/CHANGELOG.md`. Summary:

* `device_oled_screens.h`: Wi-Fi scan list, connect status, password keyboard, live log viewer and gameplay frame for the 128x64 two-colour SSD1306 (rows 0-15 yellow = title/HUD, rows 16-63 = body).
* `MINESPCLONE_SSD1306_MENU_ONLY=1` now runs gameplay on the OLED (`oledGameplayPixels`, `renderOledWorld`); the 3D view is cropped to 48 rows.
* `render_output.h`: output modes (TFT 9, OLED 13) selected in Display Settings; saved at EEPROM +11..+14.
* HUD: `STA`/`AP` address alternating every 4 s, `Slot used/total [id] Block`, fps and heap on the right (font Nx6). Crosshair is a 9x9 sprite.
* OLED-only builds never interlace (config load forces it off, the menu row is hidden).

Not done: SSD1306 compile, hardware run, saved-file log viewer on the OLED.
