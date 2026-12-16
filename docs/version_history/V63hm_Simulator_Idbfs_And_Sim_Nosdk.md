# V63hm — Simulator IDBFS export fix & `sim-nosdk` WASI host

**Timestamp:** 2026-12-16 02:45 WITA (UTC+08:00)

## Summary
Fixed the Emscripten device simulator build scripts (`build-sim.sh`, `build-sim.bat`) to include `IDBFS` in `EXPORTED_RUNTIME_METHODS`, and added a browser-side `wasi_snapshot_preview1` + IndexedDB `/data` host (`web/sim-nosdk.js`) for the experimental non-Emscripten WASI simulator build (`web/simulator.html?nosdk=1`).

## What Changed
- **Emscripten simulator fix (`build-sim.sh`, `build-sim.bat`):** Added `IDBFS` to `-sEXPORTED_RUNTIME_METHODS=FS,IDBFS,ccall,UTF8ToString,HEAPU8` so persistent `/data` storage mounts cleanly in `web/simulator.html`.
- **Non-Emscripten WASI browser host (`web/sim-nosdk.js`, `web/simulator.html`, `build_sim_nosdk.sh`, `docs/SIM_NOSDK.md`):**
  - Implemented `wasi_snapshot_preview1` syscalls, in-memory POSIX-like VFS, IndexedDB `/data` `syncfs` persistence, `HEAPU8`, `UTF8ToString`, and `ccall` matching Emscripten's `createSim` API.
  - Wired `web/simulator.html?nosdk=1` to load `web/sim-nosdk.js` + `web/sim-nosdk.wasm` while keeping `web/sim.js` as the default.
- **Node unit test (`tests/javascript/sim_nosdk_test.js`):** Exercises the WASI host, VFS operations, and IndexedDB round-trip in Node.

## Verification Status
- **Host tests:** `tests/javascript/sim_nosdk_test.js` covers the WASI host, VFS, and IndexedDB adapter in Node.
- **WASM build:** `build-sim.sh` (Emscripten) verified; `build_sim_nosdk.sh` requires a `wasm32-wasi` sysroot.
