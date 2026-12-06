# V63m — TFT variable-length menu descriptions

## Scope

Moves the TFT menu's description source to a flash-resident, ID-keyed descriptor table. Each entry now points to one null-terminated string instead of relying on four fixed description slots.

## Behavior

- TFT descriptions support any number of explicit `\\n` line breaks and wrap to the available display width.
- ANSI SGR formatting is parsed while reading flash strings through the platform-safe byte reader.
- `nullptr` and zero-length descriptions suppress the description panel, including its separator rules.
- The panel height follows the rendered text and stops before the fixed bottom status HUD.
- The TFT description pointer also supports RAM-backed runtime strings through an explicit storage flag.
- Static descriptions are stored in `PROGMEM` and looked up by `MenuItemId` through `MenuDescriptor` records.

## OLED compatibility

The OLED path is deliberately unchanged. `menuBuildItems()` still populates the legacy four-slot description fields, and `renderOledMenuScreen()` continues to build its existing two-line OLED description. The TFT descriptor adapter is called only by `renderMenuScreenTft()`.

## Validation

- `tests/cpp/menu_database_test.cpp`: PASS (`g++ -std=c++11 -O2`).
- `tests/cpp/menu_tft_descriptors_test.cpp`: PASS (`g++ -std=c++11 -Wall -Wextra -pedantic`); validates the actual descriptor header, IDs, ANSI content, multiline strings, and no-description IDs.
- Source review confirms `device_oled_menu.h` is byte-for-byte unchanged from the supplied baseline.
- Full ESP8266/ESP32 firmware compilation was not run; the Arduino toolchain is not available in this environment.
- Other existing native tests were attempted but several currently fail to compile or assert independently of this patch (including `font_adapter_test`, `menu_console_test`, and `native_test`). These are not reported as passing.
