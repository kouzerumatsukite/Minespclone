# V61o — Unified four-row menu and ANSI status console

**Integrated:** 2026-12-03 20:42:25 WITA (UTC+08:00)

## Layout

The TFT menu now uses one reusable layout for every menu state:

- A 16-pixel title/header row.
- Four full-width menu rows at the top. Longer menus scroll while keeping the selected item visible; a narrow scrollbar indicates the current range.
- Four description lines below the menu, populated from the selected item's description data.
- A four-line rolling console at the bottom.

The old inset selection rectangles and per-menu hand-positioned status panels are removed from the TFT menu. Menu item definitions, values, and descriptions are built separately from the shared renderer. The menu item count is also shared with input navigation so the display and cursor use the same menu model.

## Main menu status console

On its first menu render, the console prints exactly four status lines:

1. STA address
2. AP address
3. Free Memory in KB
4. WS Client count

Later changes to any of those values append only the changed status line. Heap reporting is quantized to whole KB to avoid logging every byte-level fluctuation. The console is retained while moving between menu pages.

## ANSI-style output

`firmware/minespclone/menu_console.h` provides a portable `MenuConsole` buffer and `menuConsolePrint()` / `menuConsolePrintLine()` UI helpers. It stores a color for each character and supports ANSI SGR:

- Standard and bright 16-color codes (`30–37`, `90–97`)
- Reset/default color (`0`, `39`), bold (`1`), and normal intensity (`22`)
- 256-color foreground (`38;5;n`)
- True-color foreground (`38;2;r;g;b`)

The console buffer occupies 256 bytes (`sizeof(MenuConsole)`) of static RAM. TFT drawing converts the stored per-character RGB565 colors into individual text writes.

## Menu labels

The Play, New World, Engine, Render, and Wi-Fi menus now display the shorter `Back` label. The OLED menu data uses the same shortened wording where applicable. Navigation behavior and menu cursor indices are unchanged.

## Validation

- `tests/cpp/menu_console_test.cpp`: ANSI colors, true color, 256-color palette, line wrapping, four-line ordering, and rolling behavior — PASS.
- Native engine test, normal and `ENGINE_SMALL_POOL` — PASS.
- Codec, noise, save-map, OLED menu, and OLED transport tests — PASS.
- `sh build-wasm.sh` — PASS.
- ESP8266 Arduino firmware compilation and physical LCD validation were not run; the Arduino/ESP8266 toolchain is unavailable in this environment.
