# Device UI portability merge

This merge takes the newer `device_ui.h` branch as the base, retaining its
`deviceUiDrawText()` / `deviceUiDrawTextf()` wrappers backed by the shared
`menuFont` engine. The Wi-Fi password keyboard's four-row interaction and
layout from the prior keyboard branch are carried forward, with text calls
routed through `deviceUiDrawText()` rather than legacy `lcd.print()` calls.

A reusable host-side 128x128 RGB565 canvas preview is available at
`tools/device_ui_canvas_preview.cpp`. It binds the existing `fonts.h` font
rasterizer to a canvas pixel callback and exports the three Wi-Fi keyboard
pages. Build/run instructions are in `tools/DEVICE_UI_CANVAS_PREVIEW.md`.

The preview is host-side tooling only. It does not replace the firmware's
LovyanGFX drawing primitives; the firmware still uses its platform pixel/shape
backend for fills and outlines, while text is handled by the portable font
engine.

Validation performed: host canvas renderer compiled and rendered ABC, 123,
and SYM 128x128 previews. No ESP8266/ESP32 firmware compilation or hardware
TFT test was performed as part of this merge.
