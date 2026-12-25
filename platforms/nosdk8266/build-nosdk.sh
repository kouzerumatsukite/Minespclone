#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
NOSDK_DIR="$ROOT_DIR/platforms/nosdk8266"
OUT_DIR="${OUT_DIR:-$NOSDK_DIR/build}"
MAIN_MHZ="${MAIN_MHZ:-160}"
IRAM_TIER="${IRAM_TIER:-3}"   # V64ap: IRAM tiers (firmware/minespclone/src/core/iram_tiers.h): 1 = IRAM_ATTR only, 2, 3 = all

CC="${XTENSA_CC:-xtensa-lx106-elf-gcc}"
CXX="${XTENSA_CXX:-xtensa-lx106-elf-g++}"
NM="${XTENSA_NM:-xtensa-lx106-elf-nm}"
SIZE="${XTENSA_SIZE:-xtensa-lx106-elf-size}"

PICOLIBC_INC="${PICOLIBC_INC:-/usr/lib/xtensa-lx106-elf/include}"
PICOLIBC_LIB="${PICOLIBC_LIB:-/usr/lib/xtensa-lx106-elf/lib}"
LIBGCC="$("$CC" -print-libgcc-file-name)"

mkdir -p "$OUT_DIR"

COMMON_FLAGS=(
  -Os
  -mlongcalls
  -mtext-section-literals
  -ffunction-sections
  -fdata-sections
  -fno-builtin
  -DMAIN_MHZ="$MAIN_MHZ"
  -DFLASH_MHZ="${FLASH_MHZ:-80}"
  -DMINESPCLONE_NOSDK=1
  -DMINESPCLONE_IRAM_TIER="$IRAM_TIER"
  -isystem "$PICOLIBC_INC"
)

echo "[nosdk8266] Compiling nosdk_boot.c (MAIN_MHZ=${MAIN_MHZ})..."
"$CC" "${COMMON_FLAGS[@]}" -std=gnu11 \
  -c "$NOSDK_DIR/nosdk_boot.c" \
  -o "$OUT_DIR/nosdk_boot.o"

echo "[nosdk8266] Compiling upstream LittleFS v2.9.3 (lfs.c, lfs_util.c)..."
LFS_FLAGS=(-DLFS_NO_DEBUG -DLFS_NO_WARN -DLFS_NO_ERROR -DLFS_NO_ASSERT)
"$CC" "${COMMON_FLAGS[@]}" "${LFS_FLAGS[@]}" -std=gnu11 \
  -c "$NOSDK_DIR/littlefs/lfs.c" \
  -o "$OUT_DIR/lfs.o"
"$CC" "${COMMON_FLAGS[@]}" "${LFS_FLAGS[@]}" -std=gnu11 \
  -c "$NOSDK_DIR/littlefs/lfs_util.c" \
  -o "$OUT_DIR/lfs_util.o"

echo "[nosdk8266] Assembling rom_trampolines.S..."
"$CC" -c "$NOSDK_DIR/rom_trampolines.S" \
  -o "$OUT_DIR/rom_trampolines.o"

echo "[nosdk8266] Compiling main.cpp (real firmware + bare-metal shims)..."
"$CXX" "${COMMON_FLAGS[@]}" \
  -std=gnu++17 \
  -fno-exceptions \
  -fno-rtti \
  -fno-threadsafe-statics \
  ${EXTRA_CXXFLAGS:-} \
  -I"$NOSDK_DIR/shim" \
  -I"$ROOT_DIR/firmware/minespclone" \
  -c "$NOSDK_DIR/main.cpp" \
  -o "$OUT_DIR/main.o"

# V64ap: template instances for the IRAM tiers up to IRAM_TIER (minespclone_nosdk.ld INCLUDEs this file in .text)
: > "$OUT_DIR/iram_tiers_local.ld"
for t in 2 3; do
  if [ "$IRAM_TIER" -ge "$t" ]; then cat "$ROOT_DIR/firmware/minespclone/iram_tier$t.ld" >> "$OUT_DIR/iram_tiers_local.ld"; fi
done

echo "[nosdk8266] Linking minespclone_nosdk.elf (IRAM tier ${IRAM_TIER})..."
"$CC" -nostdlib -mlongcalls -Wl,--gc-sections \
  -Wl,-Map="$OUT_DIR/minespclone_nosdk.map" \
  -L"$OUT_DIR" \
  -T "$NOSDK_DIR/ld/rom_addresses.ld" \
  -T "$NOSDK_DIR/ld/minespclone_nosdk.ld" \
  "$OUT_DIR/nosdk_boot.o" \
  "$OUT_DIR/rom_trampolines.o" \
  "$OUT_DIR/main.o" \
  "$OUT_DIR/lfs.o" \
  "$OUT_DIR/lfs_util.o" \
  -L"$PICOLIBC_LIB" \
  -Wl,--start-group -lc -lm "$LIBGCC" -Wl,--end-group \
  -o "$OUT_DIR/minespclone_nosdk.elf"

sym_addr() {
  local sym="$1"
  local hex
  hex="$("$NM" -n "$OUT_DIR/minespclone_nosdk.elf" | awk -v s="$sym" '$3 == s {print $1; exit}')"
  printf "%d" "0x${hex:-0}"
}

TEXT_START=$(sym_addr _text_start)
TEXT_END=$(sym_addr _text_end)
DATA_START=$(sym_addr _data_start)
DATA_END=$(sym_addr _data_end)
BSS_START=$(sym_addr _bss_start)
BSS_END=$(sym_addr _bss_end)
HEAP_START=$(sym_addr _heap_start)
HEAP_END=$(sym_addr _heap_end)
STACK_TOP=$(sym_addr _stack_top)
IROM_START=$(sym_addr _irom0_text_start)
IROM_END=$(sym_addr _irom0_text_end)

IRAM_USED=$((TEXT_END - TEXT_START))
DATA_USED=$((DATA_END - DATA_START))
BSS_USED=$((BSS_END - BSS_START))
STATIC_DRAM=$((BSS_END - DATA_START))
FREE_HEAP=$((HEAP_END - HEAP_START))
STACK_RES=$((STACK_TOP - HEAP_END))
IROM_USED=$((IROM_END - IROM_START))

echo ""
echo "=== Minespclone nosdk8266 Build Summary (MAIN_MHZ=${MAIN_MHZ}) ==="
printf "  IRAM  (.text):       %6d / 32768 B  (%.1f%%)\n" "$IRAM_USED" "$(awk "BEGIN{printf \"%.1f\", $IRAM_USED*100/32768}")"
printf "  DRAM  (.data+.bss):  %6d / 81920 B  (.data=%d, .bss=%d)\n" "$STATIC_DRAM" "$DATA_USED" "$BSS_USED"
printf "  DRAM  (free heap):   %6d B (%.2f KiB)  [stack reserved: %d B]\n" "$FREE_HEAP" "$(awk "BEGIN{printf \"%.2f\", $FREE_HEAP/1024}")" "$STACK_RES"
printf "  IROM  (.irom0.text): %6d / 983040 B (%.1f KiB)\n" "$IROM_USED" "$(awk "BEGIN{printf \"%.1f\", $IROM_USED/1024}")"
echo "  ELF: $OUT_DIR/minespclone_nosdk.elf"

if command -v esptool.py >/dev/null 2>&1; then
  echo "[nosdk8266] Generating flash images via esptool.py..."
  esptool.py --chip esp8266 elf2image --flash_mode dio --flash_size 4MB \
    -o "$OUT_DIR/minespclone_nosdk-" "$OUT_DIR/minespclone_nosdk.elf"
  echo "  Flash with: esptool.py --chip esp8266 write_flash 0x00000 $OUT_DIR/minespclone_nosdk-0x00000.bin 0x10000 $OUT_DIR/minespclone_nosdk-0x10000.bin"
fi
