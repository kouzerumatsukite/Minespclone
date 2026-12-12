# V63gr — Demo mode setting; desktop / browser input ends the demo
**Timestamp:** 2026-12-12 22:46 WITA (UTC+08:00)
Owner's report: in the desktop simulator (V63gn) the game could not be taken out of the demo camera. Request: a
Demo mode setting under Others > Experimental with Auto switch / Always demo / No demo.

## The bug
- After 12 s without input (and no web client) `updatePlayer()` turns on `player.auto_demo`. It is turned off by a
  web socket message (`server.h`), the serial keys and the USB host (V63gm).
- `desktop/device_host.h` (V63gn) feeds keys and look into `ws_ctrl` directly, without going through `server.h`, so
  nothing ever cleared `auto_demo`: once the demo started, the desktop and browser simulators stayed in it.
- Fix: `devhost::setKeys` (any key down), `look`, `mine` and `place` now end the demo, as a web socket message does.

## Others > Experimental > Demo mode
- Values: **Auto** (default, the old behaviour), **Always** (input moves you for that frame, then the demo carries
  on), **Off** (never). Left / Right / Select cycle it.
- Saved in EEPROM +20 as `0xE0 | mode`; `CONFIG_EEPROM_BYTES` is now +21, so the settings resets erase it too.
  Erased (0xFF) or unknown = Auto, so existing saves load unchanged.
- The row sits after USB keyboard on both Experimental pages (TFT and OLED-only boards).

## Validation
- Source.
- Host tests: `bash tests/ui/run.sh` rc=0.
  - Goldens updated for the intended change only: the new row, the rows after it shifted by one, the Experimental
    description ("demo mode").
  - `others_menu_test`: Experimental has 7 rows.
  - `device_host_test` (TFT, OLED, OLED+TFT): the row cycles Auto -> Always -> Off -> Auto, `0xE1` at EEPROM +20;
    in a world, Auto starts after 12 s, W and mouse look end it, Always survives input, Off never starts.
    Mutation-checked: without the `device_host.h` fix the test fails.
- Native build: `desktop/build-device-sdl.sh` builds with SDL2 on Linux and runs (dummy video driver, 5 s).
- WASM build: not run (no Emscripten here). `web/sim_main.cpp` uses the same `devhost` functions, so the browser
  simulator gets the fix once rebuilt.
- Firmware compile: not done. Hardware: not run.
