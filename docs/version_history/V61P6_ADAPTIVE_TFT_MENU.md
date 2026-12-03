# V61p.6 — Cursor-sized description panel and adaptive live console

## TFT layout

- The selected item's description is rendered with ANSI SGR foreground colors (16-color, 256-color, and true-color forms), with cyan as the default first-line color and light grey as the default for subsequent lines.
- ANSI control bytes do not advance the text cursor. Visible glyphs advance it; explicit newlines and horizontal wrapping advance the cursor vertically.
- The description panel exists only when at least one visible glyph is drawn. Its bottom edge is derived from the renderer's final cursor Y position, rather than a fixed four-line height.
- The rolling diagnostic console occupies the remaining vertical space between the optional description panel and the bottom HUD. It displays as many retained rows as fit, newest at the bottom.
- The two pinned network rows are moved to the absolute bottom of the 128-pixel TFT: STA at y=112 and AP/client/free-heap status at y=120.
- The full-screen Show Log view is unchanged. The SSD1306 renderer and its 128×64 geometry are unchanged.

## Validation

- All eight native C++ test programs pass: codec, font adapter, menu console, native engine/storage, noise, OLED menu, OLED transport, and save map.
- The WebAssembly build completes successfully.
- ESP8266 target compilation and physical TFT/OLED validation remain pending because the ESP8266 Arduino toolchain and hardware are not available in this validation environment.
