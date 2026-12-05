# V62u — One-Byte Web-Safe Menu Console Colors

- Change the per-character console color plane from `uint16_t` RGB565 to `uint8_t` web-safe palette indices.
- Use the 216-color web-safe RGB cube: each channel is one of `0, 51, 102, 153, 204, 255`; index is `R*36 + G*6 + B` (0–215).
- Quantize ANSI 16-color, xterm 256-color, and true-color SGR inputs to the nearest web-safe channel levels.
- Keep the public `lineColor()`, `displayColor()`, `historyColor()`, and `windowColor()` interfaces returning RGB565, decoding the stored palette index on read. Rendering call sites therefore remain unchanged.
- Default/reset color is web-safe white (index 215), preserving the existing white default.
- Reduce the lazy MenuConsole storage block from 2,304 bytes to 1,536 bytes: 768 bytes of characters plus 768 bytes of palette indices.

## Expected memory effect

- Saves 768 bytes of heap whenever the menu console history is allocated.
- Static RAM layout is unchanged from V62t; this patch reduces the dynamic allocation size.
- Palette conversion is performed when a color is read for rendering, not for every pixel drawn.

## Validation

- Host C++11 compile with `-Wall -Wextra -Werror` passed.
- Host tests passed for default white, ANSI red quantization, true-color green, xterm 256-color parsing, and clear/reuse.
- No Xtensa cross-build or physical ESP8266 validation is claimed.
