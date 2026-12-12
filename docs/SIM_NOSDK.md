# Experimental non-Emscripten simulator build

`build_sim_nosdk.sh` compiles `web/sim_main.cpp` using upstream LLVM/Clang's
`wasm32-wasi` target and a matching WASI sysroot. It deliberately keeps the
C++ standard library and libc; this is **not** a `-nostdlib` build.

The output is `web/sim-nosdk.wasm`. The existing `build-sim.sh` and
`web/simulator.html` remain unchanged.

## Important status

This is a compiler/build experiment, not yet a browser-runnable replacement
for the Emscripten build. The module imports WASI services for libc/POSIX-style
file operations used by `desktop/device_host.h`. A browser-side WASI host,
including a persistent implementation of the simulator's `/data` storage,
must be added before `simulator.html` can load it. The current page still
expects `sim.js`, Emscripten's modularized loader, and its FS/IDBFS API.

## Build

Set `WASI_SYSROOT` to the sysroot matching your LLVM/Clang installation:

```sh
WASI_SYSROOT=/path/to/wasi-sysroot ./build_sim_nosdk.sh
```

Alternatively set `WASI_SDK_PATH` to a WASI SDK installation; the script uses
its `share/wasi-sysroot` directory while invoking `clang++` from `PATH`.
