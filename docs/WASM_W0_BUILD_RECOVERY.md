# WASM W0 — Build Recovery

## Scope

Restore a reproducible browser WebAssembly build against the current shared Minespclone engine without importing Arduino or ESP platform headers into the browser target.

## Changes

- Include the shared no-op `device_diagnostics.h` contract in the freestanding adapter so region storage diagnostics and stack-probe macros compile without ESP dependencies.
- Complete the browser-side platform shims used by the shared engine: `millis`, `fabsf`, `isfinite`, `Serial.printf`, the limited `sscanf` formats used by world console commands, and `memcmp`.
- Complete the region-file adapter surface: read, write, size, relative seek, close, finish-write, and truncate.
- Add `hostTruncate` to the browser storage host and support opening existing files as `r+`, while preserving append and truncate-write behavior.
- Preserve the existing 52 WASM exports and browser storage namespace.

## Validation

- `sh build-wasm.sh` succeeds with clang/wasm-ld.
- Node's WebAssembly compiler accepts the generated `web/engine.wasm`.
- All 52 existing exports are present.
- Browser storage adapter smoke test passes (`labStorageTest` stage 0 and verification stage 1).
- Scene codec / canonical-to-R55 tests pass.
- Native diagnostic and plane trace tests pass.
- Generation, geography, river, map, terrain, limits, distance, ray, refinement, mixed codec, and hierarchy RGB tests pass.

## Known test caveats

- `native_sweep_trace_test.js` currently fails at the Y=56 metric-13 assertion on both the newly built WASM and the archive's pre-existing `web/engine.wasm`; this is not introduced by W0.
- `test_fog.js` also fails its final legacy color-count assertion against both the new and archived WASM; the adaptive fog regression test passes.
- The older mock-DOM `playground_test.js` and `diagnostic_rgb888_test.js` are not clean W0 gates in this environment: the former's DOM shim is missing selectors / has stale render-label expectations, and the latter expects an external fixture argument. Browser visual interaction has not been claimed as validated here.
- ESP8266 firmware compilation and physical-device validation are outside W0.

## Architecture note

The browser adapter remains freestanding. Shared engine behavior stays in `firmware/minespclone/`; browser-only host storage and timing services stay in `engine/simulator.cpp` and `web/lab.js`.
