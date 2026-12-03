# V61p Patch Instructions

Base: `Minespclone_V61o_unified_menu_console_full.zip`
Target: `Minespclone V61p — shared font engine, live diagnostics, LovyanGFX SSD1306`

## Apply

1. Back up the current project.
2. Extract this patch archive over the V61o project root, preserving the folder paths.
3. Delete the path listed in `PATCH_DELETE_FILES.txt`.
4. Keep your existing board-specific values if they differ from the defaults in `device_platform.h`.
5. Compile the firmware for the target board, then test the menu on hardware.

## Important defaults

- ST7735 CS remains GPIO4; DC remains GPIO5.
- `MINESPCLONE_SSD1306_MENU` remains `0` (OLED backend disabled by default).
- `MINESPCLONE_SSD1306_MENU_ONLY` remains `0`.
- `MINESPCLONE_OLED_MENU_PREVIEW` remains `0`.
- When enabling SSD1306 on ESP8266, default I2C pins are SDA GPIO12 (D6) and SCL GPIO2 (D4). GPIO2 must be pulled high during boot; on Wemos D1 mini it is also the onboard LED pin. Override the SDA/SCL macros if your wiring or board requires it.
- When enabling both displays, set `MINESPCLONE_SSD1306_MENU=1` and keep `MINESPCLONE_SSD1306_MENU_ONLY=0`. The OLED receives its compact menu while the ST7735 keeps the full menu and diagnostic footer.
- Set `MINESPCLONE_SSD1306_MENU_ONLY=1` only when the OLED is the sole display; gameplay output remains ST7735-only.

## Validation

The included test report is `tests/results/V61P_MENU_FONT_DIAGNOSTICS_TEST_RESULTS.txt`. Native C++ tests and the WASM build pass. ESP Arduino target compilation and physical display/I2C validation still need to be performed with the installed board core, LovyanGFX version, and hardware.
