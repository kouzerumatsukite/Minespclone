# V63l — Unified TFT text rendering

Migrates the remaining TFT text output in `device_ui.h` to the project’s custom menu text engine. Adds shared `deviceUiDrawText()` and `deviceUiDrawTextf()` helpers and applies them across the splash screen, save-progress UI, Wi-Fi manager (including scan results and keyboard), server statistics, and gameplay HUD.

Graphics primitives such as rectangle and line drawing remain on the existing LCD backend. The OLED text path is unchanged.

## Validation status

- Source audit: no remaining `lcd.print()`, `lcd.printf()`, `lcd.setCursor()`, `lcd.setTextColor()`, or `lcd.setTextSize()` calls in `device_ui.h` or `device_app.h`.
- Firmware compilation: pending.
- Physical TFT layout/rendering validation (especially Wi-Fi keyboard and save-progress UI): pending.

This is a source-level migration; it is not yet a hardware-verified release.
