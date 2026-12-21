#!/bin/sh
# Experimental non-Emscripten simulator build.
#
# This compiles the existing simulator entry points with upstream LLVM/Clang
# targeting WASI. It does NOT produce Emscripten JS glue or IDBFS support.
# A browser-side WASI host/storage adapter is a separate follow-up step.
#
# Requirements:
#   - clang++ with wasm32-wasi target support
#   - a matching WASI sysroot (set WASI_SYSROOT or WASI_SDK_PATH)
#
# Output: web/sim-nosdk.wasm
set -eu

cd "$(dirname "$0")/.."

if ! command -v clang++ >/dev/null 2>&1; then
  echo "clang++ not found; install LLVM/Clang with WebAssembly target support." >&2
  exit 1
fi

if [ -n "${WASI_SYSROOT:-}" ]; then
  SYSROOT=$WASI_SYSROOT
elif [ -n "${WASI_SDK_PATH:-}" ] && [ -d "$WASI_SDK_PATH/share/wasi-sysroot" ]; then
  SYSROOT="$WASI_SDK_PATH/share/wasi-sysroot"
else
  echo "WASI_SYSROOT is not set." >&2
  echo "Point it at a wasm32-wasi sysroot (for example: /path/to/wasi-sdk/share/wasi-sysroot)." >&2
  exit 1
fi

if [ ! -d "$SYSROOT/include/c++" ] && [ ! -d "$SYSROOT/include" ]; then
  echo "WASI sysroot does not look usable: $SYSROOT" >&2
  exit 1
fi

mkdir -p web

# The simulator uses the standard C/C++ library and POSIX-like file APIs
# through desktop/device_host.h, so this is intentionally NOT -nostdlib.
# Keep the C ABI entry points exported for a future JS/WASI host.
clang++ \
  --target=wasm32-wasi \
  --sysroot="$SYSROOT" \
  -std=gnu++17 -O2 -w \
  -Itests/ui/mock -I. \
  -fno-exceptions -fno-rtti \
  -Wl,--no-entry \
  -Wl,--export-memory \
  -Wl,--initial-memory=33554432 \
  -Wl,-z,stack-size=1048576 \
  -Wl,--export=sim_boot \
  -Wl,--export=sim_step \
  -Wl,--export=sim_need_restart \
  -Wl,--export=sim_frame \
  -Wl,--export=sim_width \
  -Wl,--export=sim_height \
  -Wl,--export=sim_keys \
  -Wl,--export=sim_look \
  -Wl,--export=sim_mine \
  -Wl,--export=sim_place \
  -Wl,--export=sim_menu \
  -Wl,--export=sim_block \
  -Wl,--export=sim_serial \
  -Wl,--export=sim_take_log \
  -Wl,--export=malloc \
  -Wl,--export=free \
  -Wl,--export=__wasm_call_ctors \
  web/sim_main.cpp \
  -o web/sim-nosdk.wasm

echo "Built web/sim-nosdk.wasm with upstream LLVM/Clang + WASI sysroot."
echo "Serve the repo root and open web/simulator.html?nosdk=1 (uses web/sim-nosdk.js)."
