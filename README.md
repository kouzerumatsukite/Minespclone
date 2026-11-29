# Minespclone V50 — architecture refactor

Open `main/main.ino` in Arduino IDE (the sketch folder must be named `main`), with `engine.h` and `server.h` beside it. Existing ESP8266 pin assignments, libraries, EEPROM layout, LittleFS file formats, WebSocket commands and benchmark camera token format are retained. Back up your world before flashing.

- `main/main.ino`: LCD configuration, platform adapter, EEPROM, menus, input, HUD and application loop.
- `main/engine.h`: single-translation-unit engine, terrain, sparse chunk pool, persistence logic, physics, projection, software renderers and optional profiling. Defaults to the original V48 axis selector (`PLANE_FAST_AXIS=0`); Newton reciprocal remains enabled (`FAST_SWEEP_RECIPROCAL=2`).
- `main/server.h`: Wi-Fi, HTTP, WebSocket handlers, embedded controller UI and telemetry. The application still coordinates benchmark/camera commands and menu state. ESP32 network include/sleep and filesystem directory branches are preparatory, not a tested ESP32 port; the LCD hardware config remains the original ESP8266 config.

## Adapter contract

Include `engine.h` once after defining `PlatformFile` (with bool conversion, size/read/write/seek/close), `PLATFORM_SEEK_CUR`, `ENGINE_IRAM`, `ENGINE_FLASH`, `platformOpen`, `platformExists`, `platformMkdir`, `platformRemoveDirectory`, `platformFreeHeap`, `platformMicros`, `platformYield`, `platformReadWord`, `platformLog`, `platformBeginPixels`, `platformEndPixels`, and `platformPixels(x,y,w,h,pixels)`. Define `static void saveConfig()` after inclusion (the engine forward-declares it). The viewport callback supports both horizontal and vertical strips. The native adapter demonstrates this interface using RAM-backed files and a framebuffer. It is not the eventual browser storage implementation.

## Native smoke test

```
g++ -std=c++11 -O2 native_test.cpp -o native_test
./native_test
g++ -std=c++11 -O2 -DTRAVERSAL_PROFILE=1 native_test.cpp -o native_profile
./native_profile
```

The test exercises metadata save/reload, procedural generation, the saved camera A coordinates and world window, and two interlaced passes per renderer. It asserts equal framebuffer checksums for HDDA and each Plane width in this scene. Vertical Sweep is intentionally not compared for equality because it uses a different projection. The scene is reconstructed using default engine settings for parameters not stored in the token, RAM-backed storage, and no imported edits; it is not a hardware pixel comparison. Native math library and floating-point behavior may differ from ESP8266.

## Verification and limits

Native GCC C++11 smoke tests passed with profiling off/on and with experimental axis selector enabled. Node syntax check passed for embedded JS. ESP8266/ESP32 compilation and physical testing were not performed (Arduino CLI and board toolchain unavailable). No WASM build, localStorage, world transfer, codec or WebGL client is implemented in this release. This is the foundation for the virtual lab, not the lab itself.

## V51 virtual laboratory

Run `python3 -m http.server 8000` in this folder, then open `http://localhost:8000/simulator.html`. The prebuilt `engine.wasm` requires no compiler. The browser uses a namespaced localStorage filesystem with Base64 binary file values. Reset deletes only the laboratory slot; do not use this for irreplaceable world saves. Storage quota/errors abort the operation; no transactional save guarantee. The UI reconstructs camera A, rather than implementing gameplay or arbitrary camera import. `node test.js` tests WASM in Node with a localStorage-compatible RAM map, including a reload with a fresh instance and pixel-by-pixel comparison. `./build.sh` rebuilds WASM with Clang and wasm-ld, without Emscripten. The freestanding adapter uses two 64 KiB allocation slots (pool and lane), simulated free heap, JS trigonometry, and host timing. All runs are instrumented. No browser GUI execution or physical board build was performed. World export/import, WebGL gameplay and compression are later work. Histogram records iterative empty cube skip attempts (2,4,8), including termination before cube exit; 8 counts fallback only. Engine histogram adds 828 B only in profile builds; default firmware remains uninstrumented. Native and WASM checksums agree for reconstructed camera A, not a hardware pixel capture. Host timings do not predict Xtensa timing.
