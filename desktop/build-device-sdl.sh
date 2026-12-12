#!/usr/bin/env bash
# V63gn: D2, the firmware UI in an SDL2 window (desktop/device_sdl.cpp over desktop/device_host.h).
set -euo pipefail
cd "$(dirname "$0")/.."

if ! command -v pkg-config >/dev/null 2>&1 || ! pkg-config --exists sdl2; then
  echo "SDL2 development package not found. Install the SDL2 package for your toolchain." >&2
  exit 1
fi

CONSOLE=""
case "$(uname -s)" in MINGW*|MSYS*|CYGWIN*) CONSOLE="-mconsole" ;; esac   # keep the serial log in the terminal
g++ -std=gnu++17 -O2 -w $CONSOLE \
  $(pkg-config --cflags sdl2) \
  -Itests/ui/mock -I. \
  desktop/device_sdl.cpp \
  -o desktop/minespclone_device.exe \
  $(pkg-config --libs sdl2) -lm

printf '\nBuilt desktop/minespclone_device.exe\n'
printf 'Run with: ./desktop/minespclone_device.exe [--tft | --oled | --dual]\n'
