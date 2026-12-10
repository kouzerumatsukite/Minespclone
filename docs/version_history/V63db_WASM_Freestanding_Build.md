# V63db — WASM CI build fixed

**Timestamp:** 2026-12-10 14:46 WITA (UTC+08:00)
**Track:** W (browser build) via a shared firmware header. No W milestone id is used because W2–W5 are undefined.

## Problem

`.github/workflows/build-wasm.yaml` runs `sh build-wasm.sh`, which compiles `engine/simulator.cpp` with `clang++ --target=wasm32 -nostdlib`. There are no libc headers on that target. Since V63v (`b6934b7`, "Move remaining firmware strings to flash"), shared headers include `platform_flash.h`, which included `<stdio.h>` and `<string.h>`:

```
engine/../firmware/minespclone/platform_flash.h:5:10: fatal error: 'stdio.h' file not found
```

Every run from `b6934b7` to `cf20c69` (V63da) failed. The last green run was `b22e139`.

## Change

`firmware/minespclone/platform_flash.h`: when `ENGINE_FREESTANDING` is defined (only `engine/simulator.cpp` defines it), skip the two libc includes and declare `strncpy` and `strcmp` with C linkage for `platformFlashCopy` / `platformStrcmpP`. The simulator defines both, plus `snprintf` and a no-op `Serial.printf`, before the engine code that expands the macros. Other targets are unchanged.

## Validation

| Level | Result |
|---|---|
| 1 source | ✅ |
| 2 host tests | 🟡 `tests/ui/run.sh` same as V63da: passes through `[PX1]`, then a pre-existing `std::out_of_range` (`substr` pos 100 > size 48) in `tests/files/handlers_test.cpp`, also on unmodified V63da |
| 3 native | ✅ `desktop/build.sh` (`native_smoke`) builds |
| 4 WASM | ✅ `sh build-wasm.sh` with clang/wasm-ld; Node loads the module, `scene(true)` = 1, `render()` returns; `console_command_test.js` passes |
| 5 firmware compile | ⬜ not run (no Arduino toolchain here); the ESP8266/ESP32 include path is byte-for-byte the same as V63da |
| 6–7 hardware | ⬜ |

Notes: `web/engine.wasm` (committed, served by GitHub Pages) is still the 2026-12-08 build and was not replaced. Most `tests/javascript/*.js` fail before this change too (`Cannot find module './lab'`).
