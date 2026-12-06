#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p saves

g++ -std=c++17 -O2 -Wall -Wextra \
  desktop/native_smoke.cpp \
  -o desktop/minespclone_native.exe \
  -lm

printf '\nBuilt desktop/minespclone_native.exe\n'
printf 'Run with: ./desktop/minespclone_native.exe\n'
