#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
NOSDK32_DIR="$ROOT_DIR/platforms/nosdk32"
LFS_DIR="$ROOT_DIR/platforms/nosdk8266/littlefs"
OUT_DIR="${OUT_DIR:-$NOSDK32_DIR/build}"
MAIN_MHZ="${MAIN_MHZ:-240}"

# Auto-detect xtensa-esp32-elf toolchain (PATH, PlatformIO, or ESP-IDF)
if ! command -v "${XTENSA32_CC:-xtensa-esp32-elf-gcc}" >/dev/null 2>&1; then
  for cand in     "$HOME/.platformio/packages/toolchain-xtensa-esp-elf/bin"     "$HOME/.platformio/packages/toolchain-xtensa-esp32/bin"     "$HOME/.espressif/tools/xtensa-esp-elf"/*/xtensa-esp-elf/bin     "$HOME/.espressif/tools/xtensa-esp32-elf"/*/xtensa-esp32-elf/bin; do
    if [ -x "$cand/xtensa-esp32-elf-gcc" ]; then
      export PATH="$cand:$PATH"
      break
    fi
  done
fi

CC="${XTENSA32_CC:-xtensa-esp32-elf-gcc}"
CXX="${XTENSA32_CXX:-xtensa-esp32-elf-g++}"
SIZE="${XTENSA32_SIZE:-xtensa-esp32-elf-size}"

command -v "$CC" >/dev/null 2>&1 || {
  echo "ERROR: xtensa-esp32-elf-gcc not found. Install ESP-IDF / PlatformIO ESP32 toolchain or set XTENSA32_CC." >&2
  exit 1
}

mkdir -p "$OUT_DIR"

COMMON_FLAGS=(
  -Os
  -mlongcalls
  -mtext-section-literals
  -ffunction-sections
  -fdata-sections
  -fno-builtin
  -DESP32=1
  -DARDUINO_ARCH_ESP32=1
  -DMAIN_MHZ="$MAIN_MHZ"
  -DMINESPCLONE_NOSDK=1
  -DMINESPCLONE_NOSDK32=1
  -DMINESPCLONE_GEN_JOBS=0
)

echo "[nosdk32] Compiling nosdk32_boot.c (MAIN_MHZ=${MAIN_MHZ})..."
"$CC" "${COMMON_FLAGS[@]}" -std=gnu11   -c "$NOSDK32_DIR/nosdk32_boot.c"   -o "$OUT_DIR/nosdk32_boot.o"

echo "[nosdk32] Compiling LittleFS v2.9.3 (lfs.c, lfs_util.c)..."
LFS_FLAGS=(-DLFS_NO_DEBUG -DLFS_NO_WARN -DLFS_NO_ERROR -DLFS_NO_ASSERT)
"$CC" "${COMMON_FLAGS[@]}" "${LFS_FLAGS[@]}" -std=gnu11   -c "$LFS_DIR/lfs.c" -o "$OUT_DIR/lfs.o"
"$CC" "${COMMON_FLAGS[@]}" "${LFS_FLAGS[@]}" -std=gnu11   -c "$LFS_DIR/lfs_util.c" -o "$OUT_DIR/lfs_util.o"

echo "[nosdk32] Compiling main.cpp (offline ESP32 rendering)..."
"$CXX" "${COMMON_FLAGS[@]}"   -std=gnu++17 -fno-exceptions -fno-rtti -fno-threadsafe-statics   -I"$NOSDK32_DIR/shim"   -I"$ROOT_DIR/firmware/minespclone"   -c "$NOSDK32_DIR/main.cpp"   -o "$OUT_DIR/main.o"

echo "[nosdk32] Linking minespclone_nosdk32.elf..."
"$CC" -nostdlib -mlongcalls -Wl,--gc-sections   -Wl,-Map="$OUT_DIR/minespclone_nosdk32.map"   -T "$NOSDK32_DIR/ld/rom_addresses.ld"   -T "$NOSDK32_DIR/ld/esp32_nosdk.ld"   "$OUT_DIR/nosdk32_boot.o"   "$OUT_DIR/main.o"   "$OUT_DIR/lfs.o"   "$OUT_DIR/lfs_util.o"   -Wl,--start-group -lc -lm -lgcc -Wl,--end-group   -o "$OUT_DIR/minespclone_nosdk32.elf"

"$SIZE" "$OUT_DIR/minespclone_nosdk32.elf" || true

if command -v esptool.py >/dev/null 2>&1 || python3 -m esptool version >/dev/null 2>&1; then
  echo "[nosdk32] Generating flashable app image minespclone_nosdk32.bin..."
  python3 -m esptool --chip esp32 elf2image     --flash_mode dio --flash_freq 40m --flash_size 4MB     -o "$OUT_DIR/minespclone_nosdk32.bin"     "$OUT_DIR/minespclone_nosdk32.elf"
  ls -lh "$OUT_DIR/minespclone_nosdk32.bin"
else
  echo "[nosdk32] Built ELF cleanly. Install esptool (pip install esptool) to convert ELF -> .bin."
fi
