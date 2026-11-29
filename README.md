# Minespclone V52 — hardware-adaptive pool

Open `main/main.ino` in Arduino IDE. In Engine / DRAM Tweak, select **Auto** (new device configurations default to Auto). Old EEPROM manual settings remain intact; select Auto explicitly to migrate. Pool allocation happens when a world is initialized, loaded or its grid is reset, not every frame. Automatic capacity is bounded by free heap minus reserve, grid capacity plus edit slots, and platform slot limit. Allocation retries reduce capacity by four slots, with a minimum allocation of 16. A failed allocation logs an error; no slots are exposed. The reserve is 14 KiB on ESP8266 and 36 KiB on ESP32. This is a policy, not a guarantee against later allocation failures. Pool memory remains allocated when individual chunks are evicted.

| Target | Grid maximum | Pool maximum | Slot index |
|---|---|---|---|
| ESP8266 | 48 x 48 x 32 | 144 | 8-bit |
| ESP32 / native / WASM | 128 x 128 x 32 | 1024 | 16-bit |

The configuration byte retains its previous EEPROM layout: zero means Auto; manual settings run from 24 to 144 (ESP8266) or 252 (ESP32), in increments of four. ESP32 fresh configuration defaults to a 96 x 96 window, but presets and existing worlds retain their own dimensions. Change Horiz Size in New World before creating a new world. Larger worlds cannot be loaded by small-grid firmware; the Continue path preserves the existing save if it cannot load it. Back up worlds before flashing. Vertical height remains limited to 16/24/32, and ray step budget still limits visibility. Larger grids incur streaming scan overhead.

LCD pin macros are grouped in main.ino. ESP8266 GPIO 14/13/4/5/16 are unchanged. ESP32 GPIO 18/23/5/27/33 and SPI2_HOST are example defaults for classic ESP32 DevKit; edit for your board. ESP32 uses the ordinary allocator, not an explicit PSRAM allocator. Actual ESP32 and ESP8266 builds and wiring are untested; no Arduino toolchain available. Existing ESP32 networking adapter remains preparatory; concurrent WebSocket callbacks have not been stress-tested. No codec, world transfer or WebGL client changes.

Native tests: `g++ -std=c++11 -O2 native_test.cpp -o native_test && ./native_test`; repeat with `-DENGINE_SMALL_POOL` for compact layout. Tests cover pool exhaustion, release/reuse, low simulated heap, larger procedural scene with 393 occupied slots, matching renderer checksums, and original reference scene. WASM lab remains pinned to the 40-slot reference scene for reproducibility; larger-grid tests currently run natively. WASM storage keeps the V51 namespace. Run `node test.js` for reference pixel comparisons. The prebuilt wasm is included.

## Earlier architecture and laboratory notes (historical)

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
