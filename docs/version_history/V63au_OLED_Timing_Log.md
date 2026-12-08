# V63au — serial `[OLED-TIME]`: render time vs flush time
**Timestamp:** 2026-12-08 19:52 WITA (UTC+08:00)
New once-per-second line printed right after `[FPS]` in OLED-only builds: `[OLED-TIME] render X ms avg (max Y) | hud Z ms | flush W ms avg (max V) | N frames`. `render` = engine trace plus dithering into the 1-bit canvas (the time to write pixels into the buffer; it includes the `platformYield()` calls inside the renderer, so Wi-Fi work shows up here); `hud` = HUD and crosshair draw; `flush` = the I2C transfer of the canvas to the SSD1306 (`oledMenuPresent`). Server mode is not counted. Includes V63at (48-row render window).
Validation: source; host `tools/oled_gameplay_check.sh` and UI goldens pass; firmware compile and hardware not run.

