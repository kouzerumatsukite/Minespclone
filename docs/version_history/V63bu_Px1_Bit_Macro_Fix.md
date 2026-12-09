# V63bu — `bit` macro clash in px1.h

**Timestamp:** 2026-12-09 21:55 WITA (UTC+08:00)

ESP8266 core 3.1.2 `Arduino.h:157` has `#define bit(b) (1UL << (b))`. `px1::Decoder::bit()` was expanded by it, which broke every line that called it. The method is now `readBit()`.

The host mocks define the same function-like core macros, so a future clash fails in `tests/ui/run.sh` instead of only in the Arduino IDE. Rule (AGENTS.md): do not name functions, methods or variables `bit`, `_BV`, `lowByte`, `highByte`, `bitRead`, `bitSet`, `bitClear`, `bitWrite`, `min`, `max`, `abs`, `round`, `constrain`, `sq`, `radians`, `degrees`.
