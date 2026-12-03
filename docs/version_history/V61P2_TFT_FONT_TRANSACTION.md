# V61p.2 — TFT font pixel transaction fix

The TFT font adapter now uses LovyanGFX `writePixel()` from its font pixel callback. The callback is invoked while `menuFontBeginTft()` has an explicit `startWrite()` transaction open, so it must use the transaction-level pixel primitive rather than the self-contained `drawPixel()` API. This avoids opening/closing a high-level drawing operation for every glyph pixel and avoids nested transaction behavior.

The native font-adapter mock now distinguishes `writePixel()` from `drawPixel()` and asserts that glyph rendering uses only the transaction-level path.

This is a targeted runtime-crash hypothesis based on the reported sequence (menu rectangles render, then the first custom-font text causes an ESP8266 Exception 3). It does not prove the hardware crash is fixed. ESP8266/ESP32 Arduino target compilation and physical display validation remain required. If the crash persists, capture the matching `.elf` and `.map` files from the Arduino build cache for exact stack decoding.
