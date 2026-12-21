# Minespclone native desktop targets

Ready-built Windows programs: open the latest **Desktop executables (Windows)** run in the repository's Actions tab and download the `minespclone-desktop-windows` artifact (the three `.exe` files with the DLLs they need). To build them yourself, follow the steps below.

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

## D2 — the firmware UI in an SDL2 window (V63gn)

The whole device: boot, splash, every menu, Memory view, logs, world saves and gameplay, drawn exactly as on the
board. `device_host.h` compiles the firmware against the host Arduino layer the UI tests use (`tests/ui/mock`):
LovyanGFX draws into a 128×128 RGB565 framebuffer and a 1 KB SSD1306 page buffer, LittleFS is a folder, EEPROM is
`eeprom.bin`, Wi-Fi and the web server are stubs. `web/simulator.html` runs the same file in the browser.

```bash
bash desktop/build-device-sdl.sh          # or desktop\build-device-sdl.bat
./desktop/minespclone_device.exe          # --tft (default), --oled, --dual; --data DIR (default ./device_data)
```

- **Display:** the firmware's own detection decides, against a simulated SSD1306: none for TFT, one on D2/D1 for
  OLED, one on D4/D6 for OLED + TFT. **F2** cycles them; that is a restart, like swapping the panel.
- **Keys** (as the web controller): W A S D, arrows, Space / Enter, Shift, E mine, Q place, M menu, 1-3 block.
  Click to capture the mouse (look, left = mine, right = place), Esc lets it go, F12 quits.
- **Grey OLED:** Experimental > OLED Special Mode > Grey Gameplay works (I2C transport). The window mixes the bit
  planes the way the panel's plane cycling looks to the eye. Each plane adds its contrast / 255 to the light, and the
  total is averaged over the planes, then gamma encoded. So each plane's contrast setting changes the picture.
- **Restarts** (Others > Reset, the settings resets) start the program again with the same display and data.
- The device's serial log prints in the terminal.

## Files

- `native_platform.h`: desktop implementations of timing, diagnostics, file
  storage, memory/yield hooks and RGB565 framebuffer writes.
- `native_smoke.cpp`: D0 executable entry point.
- `native_sdl.cpp`: D1 SDL2 window/presentation entry point.
- `build.sh` / `build.bat`: D0 build helpers.
- `build-sdl.sh` / `build-sdl.bat`: D1 SDL2 build helpers.
- `device_host.h`: D2 (and the browser device simulator): the firmware on a PC, display simulation, input.
- `device_sdl.cpp`: D2 SDL2 window. `build-device-sdl.sh` / `build-device-sdl.bat`: its build helpers.


## Windows executables

Executables are not committed. `.github/workflows/desktop-windows.yml` builds them with MSYS2 UCRT64 on every push to `main` that touches the desktop or firmware code, and uploads them with their DLLs as the `minespclone-desktop-windows` artifact. The Linux job in `tests.yml` only checks that the targets compile.
