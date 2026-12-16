# Experimental non-Emscripten simulator build

`build_sim_nosdk.sh` compiles `web/sim_main.cpp` using upstream LLVM/Clang's
`wasm32-wasi` target and a matching WASI sysroot. It deliberately keeps the
C++ standard library and libc; this is **not** a `-nostdlib` build.

The output is `web/sim-nosdk.wasm`, paired with `web/sim-nosdk.js` (a
browser-side `wasi_snapshot_preview1` host and IndexedDB `/data` storage
adapter matching Emscripten's `createSim` + `FS`/`IDBFS` API).

## Status

- `web/sim-nosdk.js` implements the `wasi_snapshot_preview1` host, in-memory
  POSIX-like VFS, `/data` IndexedDB `syncfs` persistence, `HEAPU8`, `UTF8ToString`,
  and `ccall` (`tests/javascript/sim_nosdk_test.js` exercises the WASI host,
  VFS, and IndexedDB round-trip in Node).
- `web/simulator.html?nosdk=1` loads `web/sim-nosdk.js` + `web/sim-nosdk.wasm`;
  the default `web/simulator.html` continues to use `web/sim.js`.
- Compiling `web/sim-nosdk.wasm` itself requires `clang++` with `wasm32-wasi`
  and a WASI sysroot.

## Build & Run

Set `WASI_SYSROOT` to the sysroot matching your LLVM/Clang installation:

```sh
WASI_SYSROOT=/path/to/wasi-sysroot ./build_sim_nosdk.sh
```

Alternatively set `WASI_SDK_PATH` to a WASI SDK installation; the script uses
its `share/wasi-sysroot` directory while invoking `clang++` from `PATH`.

Then serve the repository root and open `web/simulator.html?nosdk=1`.
