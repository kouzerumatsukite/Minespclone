# V61p.6 patch instructions

1. Back up the V61p.5 project and saved worlds.
2. Extract this patch ZIP over the project root, preserving directory paths.
3. Build and flash the ESP8266 firmware.
4. Verify descriptions with one through four non-empty lines, empty descriptions, ANSI color escapes, and long lines that wrap. Confirm panel height follows the final rendered cursor position.
5. Verify the rolling console expands/contracts with the available space and remains immediately above the two-row HUD pinned to the bottom of the TFT.
6. Open Show Log and confirm its full-screen scrolling behavior is unchanged.
7. If the SSD1306 menu is enabled, confirm its existing 128×64 layout remains unchanged.

All eight native C++ tests and the WebAssembly build pass. ESP8266 target compilation and physical display validation remain pending.
