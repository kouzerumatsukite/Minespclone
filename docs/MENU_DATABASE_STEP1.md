# Menu database refactor — Step 1

## Scope

This checkpoint introduces the type system for a declarative menu database. It does **not** migrate `menuBuildItems()`, alter menu navigation, or change action execution.

## Added

- `firmware/minespclone/menu_database.h`
  - Separate `MenuPageId` and `MenuItemId` enumerations.
  - `MenuAction` and tagged `MenuActionParam` definitions.
  - `MenuDescriptor` containing stable item ID, name, ANSI-capable description, action, and parameter.
  - `menuDatabaseRead()` to copy a descriptor out of flash before accessing its fields.
  - `menuDatabaseReadChar()` to read flash-resident strings byte-by-byte.
- `tests/cpp/menu_database_test.cpp`
  - Host test fixture using `PROGMEM` declarations.
  - Verifies descriptor copying, IDs, action parameters, and ANSI-prefixed description bytes.

## Memory model

Static descriptor tables and their referenced strings are intended to be declared `PROGMEM`. Runtime values (for example `Slot 2`, `V-Sweep`, or a generated log filename) are deliberately not part of `MenuDescriptor`; they will remain runtime data during later migration steps.

On ESP8266/ESP32/AVR, descriptor reads use `memcpy_P()` and string reads use `pgm_read_byte()`. Host builds use ordinary memory access so the data model can be tested independently.

## Validation

```sh
g++ -std=c++11 -O2 -Wall -Wextra -Werror \
  tests/cpp/menu_database_test.cpp -o menu_database_test
./menu_database_test
```

Result: `menu_database_test: PASS`.

## Not yet migrated

The existing `DeviceMenuItem`, `menuBuildItems()`, TFT/OLED rendering, and menu input/action handling are unchanged. Those will be migrated in subsequent checkpoints, one at a time.
