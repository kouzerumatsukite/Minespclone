# V62u — One-Byte Web-Safe Menu Console Colors

- Replace the 16-bit RGB565 color history with one-byte indices into a 216-color web-safe RGB palette.
- Quantize ANSI 16-color, xterm 256-color, and true-color SGR inputs to the web-safe cube.
- Preserve RGB565-returning color accessors so existing rendering code does not need to change.
- Reduce lazy console history allocation from 2,304 bytes to 1,536 bytes (save 768 bytes).

See `V62u_MenuConsole_WebSafe_Colors.md` for palette layout and validation details.
