# V61p — Shared font engine, pinned network status, and live diagnostics

Integrated: 2026-12-03 21:27:58 WITA (UTC+08:00)

## Shared project font renderer

- Bring the user's `fonts.h` engine and its font assets into `firmware/minespclone/`.
- Use the variable-width `font_kouzuNx7` glyph set for both the ST7735 menu and the 128x64 OLED menu.
- Remove the old fixed 5x7 glyph drawer from the OLED canvas and replace the TFT menu's LovyanGFX built-in text calls with the shared renderer.
- TFT output uses an RGB565 pixel callback with background-aware alpha blending and horizontal clipping. OLED output uses a monochrome callback writing directly into the 1-bit page-major canvas.
- Add `MINESPCLONE_FONT_ASSETS_MINIMAL` as an asset-selection guard in `fonts.h`; the firmware defines it and includes only `font_kouzuNx7`, while the full font collection remains the default for other users. This keeps unused font data out of the firmware image.

The TFT menu keeps its existing geometry: four menu rows, four selected-item description lines, and a four-row footer. Text uses a 7-pixel-high variable-width font with an 8-pixel line rhythm. The OLED keeps its independent 128x64 layout with two visible menu rows and two information rows. In dual-display mode the OLED shows that compact layout while the ST7735 keeps the full menu and diagnostic footer; the TFT is no longer overwritten with an OLED preview.

## Pinned network status and diagnostic log

The TFT footer now has four physical text rows:

| Row | Content | Behavior |
|---|---|---|
| 1 | `STA <IP>` | Pinned; green when connected, red when offline |
| 2 | `AP <IP> WS:<count> FREE:<KB>K` | Pinned; updated in place |
| 3 | Latest diagnostic line | Rolling log |
| 4 | Previous diagnostic line | Rolling log |

The `MenuConsole` buffer stores 24 characters per line and retains the newest two diagnostic lines. `platformLog()` now fans messages out to both Serial and the on-screen console. Error-like messages are red; warnings/retries/fallbacks are yellow; ordinary diagnostics are light gray. Existing ANSI SGR color support remains available. The pinned network rows are not inserted into the rolling log and cannot be scrolled away by errors.

The OLED main-menu information rows also include STA, AP, WebSocket client count, and free heap. The OLED layout has no separate scrolling diagnostic region, so the rolling log remains a TFT footer feature.

## LovyanGFX SSD1306 backend

- Replace the optional Adafruit SSD1306 backend with LovyanGFX `Panel_SSD1306` + `Bus_I2C`.
- A small `Panel_SSD1306` subclass exposes the panel's protected 1-bit buffer; `OledMenuCanvas` binds to that buffer after `oled.init()`.
- A menu redraw writes directly to the panel buffer and calls `oled.display(0, 0, 128, 64)` once to mark and flush the full panel region. No duplicate 1 KiB OLED framebuffer or frame copy is used when the physical OLED backend is enabled.
- ESP8266 I2C defaults are SDA GPIO12 (D6), SCL GPIO2 (D4), avoiding the ST7735's CS GPIO4 and DC GPIO5. GPIO2 must remain pulled high during boot; on Wemos D1 mini it is also the onboard LED pin. ESP32 defaults remain GPIO21/22.
- Existing display defaults are preserved: ST7735 CS=4, DC=5; `MINESPCLONE_SSD1306_MENU=0`; `MINESPCLONE_SSD1306_MENU_ONLY=0`; `MINESPCLONE_OLED_MENU_PREVIEW=0`.

LovyanGFX upstream exposes `Bus_I2C` for ESP8266 and `Panel_SSD1306` derives from its 1-bit buffered OLED panel. See the upstream [ESP8266 Bus_I2C definition](https://github.com/lovyan03/LovyanGFX/blob/master/src/lgfx/v1/platforms/esp8266/Bus_I2C.hpp), [SSD1306 panel definition](https://github.com/lovyan03/LovyanGFX/blob/master/src/lgfx/v1/panel/Panel_SSD1306.hpp), and [LGFXBase display API](https://github.com/lovyan03/LovyanGFX/blob/master/src/lgfx/v1/LGFXBase.hpp).

## Tests

PASS:
- `tests/cpp/font_adapter_test.cpp` — variable-width measurements, status-line fit, RGB565 callback, clipping, and Lovyan write transaction boundaries.
- `tests/cpp/oled_menu_test.cpp` — 128x64 layout, scrolling, selected-row inversion, variable-width rendering, and clipping.
- `tests/cpp/oled_transport_test.cpp` — direct 1-bit panel-buffer binding, page-major writes, and no-copy behavior.
- `tests/cpp/menu_console_test.cpp` — 24-column/two-row rolling output, ANSI colors, wrapping, and chronological display.
- All existing C++ native tests: codec, engine, small-pool engine, noise, and save-map checks.
- `sh build-wasm.sh`.

Not verified in this environment:
- ESP8266/ESP32 Arduino firmware compilation (Arduino CLI/core and the installed LovyanGFX target package are not available here).
- Physical ST7735/SSD1306 rendering, I2C communication, and visual readability on the hardware.
- Legacy JavaScript suite (not a V61p UI gate): 25 tests passed, 13 failed on pre-existing stale expected values, incomplete DOM mocks, or missing historical/alternate-WASM fixtures, and the V59i cross-version test was skipped because its historical fixture is absent. No JavaScript source changed and `web/engine.wasm` is byte-identical to the V61o baseline; standalone `lab.js` and `volume_gl_test.js` also exited successfully.

## Notes

- Splash and save-progress overlays outside the interactive menu retain their existing LovyanGFX text calls; this change targets the menu and OLED menu renderer.
- The OLED splash now uses LovyanGFX's text API rather than Adafruit_GFX symbols.
- `Saving metadata...`, the existing CS/DC pins, and the OLED feature defaults remain unchanged.
