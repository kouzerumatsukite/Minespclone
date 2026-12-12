# V63gn — Device UI on the desktop (SDL2) and in the browser; render lab renamed
**Timestamp:** 2026-12-12 20:36 WITA (UTC+08:00)
Owner's request: put the firmware UI in the desktop build (a new file beside the SDL renderer), rename
web/simulator.html to renderlab.html, make simulator.html the same as the desktop. Later in the same request: simulate
the multi-bit (grey) OLED on both, let each plane's brightness (contrast) change the output, and gamma-adjust that math.

## What was added
- **desktop/device_host.h** (new): the whole firmware (appSetup / appLoop: splash, menus, settings, Memory view,
  logs, saves, gameplay) on a PC.
  - It compiles against the host Arduino layer of the UI tests (tests/ui/mock).
  - millis() follows the caller's clock.
  - LittleFS is `DIR/fs`; EEPROM is `DIR/eeprom.bin`, saved whenever it changes.
  - The serial log goes to a callback.
  - Input goes where the web controller's goes (ws_ctrl key bits, look, mine / place, M, 1-3), so keys mean the
    same as in the browser controller.
  - The display is chosen by the firmware's own displayDetect() against a simulated SSD1306 on the mock GPIO: none =
    TFT, one on D2/D1 = OLED, one on D4/D6 = OLED + TFT.
  - A firmware restart (Reset, settings resets) is reported to the frontend, which starts a fresh process / page.
  - render() gives 0xAARRGGBB pixels: TFT 128x128, OLED 128x64 (yellow rows 0..15, blue body), or both stacked.
- **Grey (multi-bit) OLED:** the firmware's I2C grey transport runs on the host (the SPI transports fall back to I2C,
  as the firmware does without the D7/D6 wiring). render() mixes the planes the way plane cycling looks to the eye:
  - each shown plane whose bit is set adds `contrast[k] / 255` of light, divided by the number of planes;
  - Show plane = off leaves that plane's time slot dark;
  - planes 1.. hold only the game pages, and the HUD comes from plane 0 in every plane;
  - the light is linear, so each pixel's panel colour is taken to linear light, scaled and gamma encoded (sRGB) again;
  - so changing a plane's contrast shows how much that plane contributes.
- **desktop/device_sdl.cpp** (new, D2) + build-device-sdl.sh / .bat:
  - the SDL2 window, scale 5 (4 for OLED + TFT);
  - keys as the web controller; click captures the mouse (look, left = mine, right = place), Esc releases;
  - F2 cycles TFT / OLED / both (re-exec), F12 quits;
  - the serial log prints in the terminal; data in `./device_data` (`--data DIR`).
- **web/simulator.html** (new) + **web/sim_main.cpp** + build-sim.sh / build-sim.bat:
  - the same device in the browser, built with Emscripten (MODULARIZE, IDBFS mounted at /data so worlds, logs and
    settings persist);
  - display buttons (reload with `?screen=`), zoom, key help, a serial log panel, a serial input line, "Erase saved
    data";
  - if web/sim.js is not built yet, the page says how to build it and links the render lab.
- **web/renderlab.html:** the former simulator.html (render lab), unchanged. Links updated:
  - map.html, doc.html (+ Render Lab link), README, AGENTS.md, web/CHANGELOG.md;
  - the tests/javascript files that read it.
  - index.html still opens simulator.html.
- **tests/ui/mock/FS.h:** portable for the desktop / web builds: mkdir with one argument on Windows, format() removes
  the tree in C++ (no shell), rename() replaces the target on Windows as LittleFS does.

## Validation
- Source.
- Host tests: `tests/ui/run.sh` rc=0, including:
  - new `device_host_test`, run once per display (TFT, OLED, OLED + TFT):
    - detection picks the wired display;
    - the menu is drawn and keys move it;
    - a setting lands in eeprom.bin;
    - a world starts and looking around changes the picture;
    - OLED grey: 2 bits, three or more levels, plane 1 contrast 0 changes the picture, and hiding plane 1 equals
      contrast 0;
    - Reset asks for a restart;
  - compile checks of device_sdl.cpp (against a declared-only SDL stub, tests/ui/sdl_stub/SDL.h) and of
    web/sim_main.cpp (g++ and clang).
- tests/javascript after the rename: `mixed_fast_test` reads renderlab.html and passes. `native_sweep_ui_test` and
  `rgb_controls_ui_test` stop at `setInterval is not defined` in their mock DOM, exactly as they did on V63gl before
  the rename, so this is not caused by it.
- **Not done here:**
  - SDL2 is not installed in this environment, so the window was not built or run;
  - Emscripten is not installed, so sim.js / sim.wasm were not built and simulator.html was not run (its script
    passes `node --check`);
  - the Windows / MinGW build was not tried.
- Firmware: no firmware source changed (version string only), so firmware compile and hardware run are as for V63gm.
