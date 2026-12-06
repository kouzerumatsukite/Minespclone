# Minespclone native desktop targets

## D0 — native engine smoke test (no SDL2)

This target validates that the shared engine can be compiled and run as a native
C++17 program without Arduino or SDL2.

From the repository root in the MSYS2 UCRT64 terminal:

```bash
bash desktop/build.sh
./desktop/minespclone_native.exe
```

The smoke target initializes a new world, exercises preload/generation, renders
one viewport into a 128x128 RGB565 framebuffer, verifies a framebuffer hash,
and performs a save/reload voxel round-trip.

## D1 — SDL2 framebuffer window

Install the UCRT64 compiler, SDL2 and pkg-config:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-SDL2 mingw-w64-ucrt-x86_64-pkgconf
```

Then build and run:

```bash
bash desktop/build-sdl.sh
./desktop/minespclone_sdl.exe
```

Or run `desktop\build-sdl.bat` from a UCRT64-enabled Windows command prompt.
Press **Esc** or close the window to exit.

D1 intentionally has no gameplay input or desktop UI yet. It initializes the
shared engine, calls its existing `engineRenderViewport()`, and presents the
existing RGB565 framebuffer through an SDL2 streaming texture. The engine
renderer and firmware/browser backends are not modified. The SDL2 window is
resizable and uses nearest-neighbor scaling to preserve the pixel look.

## Files

- `native_platform.h`: desktop implementations of timing, diagnostics, file
  storage, memory/yield hooks and RGB565 framebuffer writes.
- `native_smoke.cpp`: D0 executable entry point.
- `native_sdl.cpp`: D1 SDL2 window/presentation entry point.
- `build.sh` / `build.bat`: D0 build helpers.
- `build-sdl.sh` / `build-sdl.bat`: D1 SDL2 build helpers.
