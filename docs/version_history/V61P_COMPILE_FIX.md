# V61p.1 — Arduino `min` / `max` overload compile fix

Applied: 2026-12-03 21:35:00 WITA (UTC+08:00)

## Cause

The OLED menu header defined global function templates named `min` and `max` for host compatibility. Arduino ESP8266 headers make the standard-library overloads visible as well. When `fonts.h::font_setClip()` called `min()` and `max()` without qualification, both the local templates and standard-library overloads were viable, producing ambiguous-call errors.

## Changes

- Remove the homemade `min()` and `max()` templates from `device_oled_menu.h`; no other code in that header requires them.
- Replace the two unqualified calls in `font_setClip()` with conditional expressions. This preserves the original behavior: clamp the minimum X bound to zero and the maximum X bound to `CANVAS_WIDTH`.
- Extend `font_adapter_test.cpp` to import `std::min` and `std::max` before including `device_oled_menu.h`, reproducing the overload visibility that triggered the firmware error. The test also checks negative, over-width, bounded, and reset clipping values.

## Validation

Passed with `g++ -std=c++11 -O2 -Wall -Wextra -Werror`:

- `font_adapter_test.cpp`
- `menu_console_test.cpp`
- `oled_menu_test.cpp`
- `oled_transport_test.cpp`

Also passed the existing native regression tests:

- `codec_test.cpp` (20,000 codec round trips and truncated-stream checks)
- `native_test.cpp`
- `native_test.cpp` with `-DENGINE_SMALL_POOL`
- `noise_test.cpp`
- `save_map_test.cpp`

Not run: ESP8266/ESP32 Arduino target compilation and physical display testing. The host regression reproduces the C++ overload collision, but it does not replace a compile with the user's installed ESP8266 Arduino core and LovyanGFX library.
