# V61Q — Shared LCD/OLED menu model

- Make the LCD and SSD1306 menu use the same `menuBuildItems()` data for item labels, values, and all four description strings.
- Centralize page-title selection in `menuTitleForState()` so both displays use identical title text.
- Keep the OLED compact: one title/page row, two selectable menu rows, two description rows, and the same two-line STA/AP status HUD rendered by the LCD.
- The OLED HUD now reports STA connection state, AP address, WebSocket client count, and free heap using the same wording and values as the LCD.
- Enable the TFT-based OLED preview path so the 128x64 menu can be inspected without the physical SSD1306.
- Update OLED native regression tests for the new 128x64 layout and direct framebuffer path.

Validation: strict native tests for OLED menu rendering, OLED framebuffer transport, menu console, and font adapter pass. Full native suite and target build status are recorded with the release archive.
