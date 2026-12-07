# V63n — OLED description marquee and STA/AP HUD rotation

**Timestamp:** 2026-12-07 12:24 WITA (UTC+08:00)

## Changes

- Selected-item descriptions enter from the right edge and move right-to-left.
- Marquee origin follows `x = 128 - t`, with `t` advancing in pixels from zero and capped at the measured description width.
- The two description rows animate independently using their own measured pixel widths.
- Selection/page changes reset the marquee to `t = 0`.
- Animation uses `millis()` and wrap-safe unsigned elapsed-time checks; it does not block the main loop.
- The main-menu bottom HUD alternates between STA and AP slides every 4000 ms.
- Both slides are shown regardless of whether that mode is enabled or currently connected/active. The text distinguishes disabled/unavailable from ready/connected or inactive/waiting.
- The shared second HUD line continues to show WebSocket client count and free heap.

## Preserved behavior

- Existing 128x64 canvas and menu layout remain unchanged.
- Existing OLED feature guards and default pin configuration remain unchanged.
- TFT menu rendering and TFT description storage are not modified.

## Validation

- Source archive integrity verified before editing.
- `tests/cpp/oled_marquee_test.cpp`: PASS (marquee offset changes the rendered output while retaining the fixed description viewport).
- `tests/cpp/menu_tft_descriptors_test.cpp`: PASS.
- Existing `tests/cpp/oled_menu_test.cpp` still fails at its row-39 assertion; reproduced the same failure against the unmodified V63n TFT word-wrapping baseline header, so it is pre-existing.
- Hardware timing, display output, and full ESP8266/ESP32 firmware builds remain to be verified on the target toolchains.
