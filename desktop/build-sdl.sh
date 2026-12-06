#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

if ! command -v pkg-config >/dev/null 2>&1 || ! pkg-config --exists sdl2; then
  echo "SDL2 development package not found. Install the SDL2 package for your toolchain." >&2
  exit 1
fi

mkdir -p saves
g++ -std=c++17 -O2 -Wall -Wextra \
  $(pkg-config --cflags sdl2) \
  desktop/native_sdl.cpp \
  -o desktop/minespclone_sdl.exe \
  $(pkg-config --libs sdl2) -lm

printf '\nBuilt desktop/minespclone_sdl.exe\n'
printf 'Run with: ./desktop/minespclone_sdl.exe\n'
