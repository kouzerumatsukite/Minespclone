# V63gw — Experimental non-Emscripten simulator build target

**Timestamp:** 2026-12-13 06:44 WITA (UTC+08:00)

## Changes

- Added `build_sim_nosdk.sh`.
- The script invokes upstream `clang++` with `--target=wasm32-wasi` and a caller-configured WASI sysroot.
- It compiles the existing `web/sim_main.cpp` and writes `web/sim-nosdk.wasm`.
- Added `docs/SIM_NOSDK.md` with build requirements and current limitations.
- Existing `build-sim.sh`, `build-wasm.sh`, and browser pages are unchanged.

## Scope and limitations

This is a no-Emscripten build experiment, **not** a fully freestanding `-nostdlib` build. It retains libc and the C++ standard library supplied by the WASI sysroot.

The generated module is a WASI module. It is not yet a drop-in browser replacement for the Emscripten-generated `sim.js` / `sim.wasm` pair. A browser-side WASI host and persistent storage bridge are still required. The existing `web/simulator.html` remains on the Emscripten path.

## Validation status

- Script and archive syntax/integrity checks: performed.
- WASM compilation: not performed; no configured WASI sysroot was available in the build environment.
- Browser execution and persistence: not implemented or tested.
- Firmware behavior: unchanged.
