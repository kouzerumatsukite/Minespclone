# Minespclone native D0 smoke target

This target validates that the shared engine can be compiled and run as a native
C++17 program without Arduino or SDL2. It is the first desktop portability step;
it is not yet an interactive game frontend.

## Build on Windows (MSYS2 UCRT64)

Install the UCRT64 GCC toolchain, open the UCRT64 terminal at the repository
root, and run:

```bash
bash desktop/build.sh
./desktop/minespclone_native.exe
```

Or from Windows Command Prompt with UCRT64 `bin` on `PATH`:

```bat
desktop\build.bat
desktop\minespclone_native.exe
```

The executable uses `saves/` under the repository root for its native world
storage. The smoke target initializes a new world, exercises the real world
preload/generation path, renders one viewport into a 128x128 RGB565 framebuffer,
calculates a framebuffer hash, and exits.

## Files

- `native_platform.h`: desktop implementations of timing, diagnostics, file
  storage, region enumeration, memory/yield hooks, and framebuffer writes.
- `native_smoke.cpp`: D0 executable entry point.
- `build.sh` / `build.bat`: UCRT64 build helpers.

The firmware adapter and browser/WASM sources are not modified by this target.
