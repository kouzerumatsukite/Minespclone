#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
NONOS_DIR="$ROOT_DIR/platforms/nonos8266"
NOSDK_DIR="$ROOT_DIR/platforms/nosdk8266"
OUT_DIR="${OUT_DIR:-$NONOS_DIR/build}"
MAIN_MHZ="${MAIN_MHZ:-160}"
MMU_4816="${MMU_4816:-0}"
IRAM_TIER="${IRAM_TIER:-2}"   # V64ap: IRAM tiers (firmware/minespclone/src/core/iram_tiers.h): 1 = IRAM_ATTR only, 2 = + tier 2

# Auto-discover ESP8266 NONOS SDK (bundled with esp8266/Arduino package or standalone NONOS_SDK_DIR)
if [ -z "${NONOS_SDK_DIR:-}" ]; then
  for cand in \
    "$HOME"/.arduino15/packages/esp8266/hardware/esp8266/*/tools/sdk \
    "$HOME"/Library/Arduino15/packages/esp8266/hardware/esp8266/*/tools/sdk; do
    if [ -d "$cand/lib/NONOSDK22x_190703" ]; then
      NONOS_SDK_DIR="$cand"
      break
    fi
  done
fi

if [ -z "${NONOS_SDK_DIR:-}" ] || [ ! -d "$NONOS_SDK_DIR/lib" ]; then
  echo "ERROR: Could not find ESP8266 NONOS SDK directory." >&2
  echo "Install esp8266:esp8266 via arduino-cli or set NONOS_SDK_DIR=/path/to/tools/sdk" >&2
  exit 1
fi

# Auto-discover matching xtensa-lx106-elf toolchain from Arduino15 if not overridden
if [ -z "${XTENSA_CC:-}" ]; then
  for bindir in \
    "$HOME"/.arduino15/packages/esp8266/tools/xtensa-lx106-elf-gcc/*/bin \
    "$HOME"/Library/Arduino15/packages/esp8266/tools/xtensa-lx106-elf-gcc/*/bin; do
    if [ -x "$bindir/xtensa-lx106-elf-gcc" ]; then
      XTENSA_BIN="$bindir"
      break
    fi
  done
fi

CC="${XTENSA_CC:-${XTENSA_BIN:+$XTENSA_BIN/}xtensa-lx106-elf-gcc}"
CXX="${XTENSA_CXX:-${XTENSA_BIN:+$XTENSA_BIN/}xtensa-lx106-elf-g++}"
NM="${XTENSA_NM:-${XTENSA_BIN:+$XTENSA_BIN/}xtensa-lx106-elf-nm}"
OBJCOPY="${XTENSA_OBJCOPY:-${XTENSA_BIN:+$XTENSA_BIN/}xtensa-lx106-elf-objcopy}"

SDK_VER_DIR="${NONOS_SDK_VER:-NONOSDK22x_190703}"
LWIP_LIB="${LWIP_LIB:-lwip2-536}"

if [ "$MMU_4816" = "1" ]; then
  MMU_FLAGS=(-DMMU_IRAM_SIZE=0xC000 -DMMU_ICACHE_SIZE=0x4000)
  IRAM_CAP=49152
else
  MMU_FLAGS=(-DMMU_IRAM_SIZE=0x8000 -DMMU_ICACHE_SIZE=0x8000)
  IRAM_CAP=32768
fi
VTABLE_FLAGS=(-DVTABLES_IN_FLASH)

mkdir -p "$OUT_DIR"

COMMON_FLAGS=(
  -Os
  -mlongcalls
  -mtext-section-literals
  -ffunction-sections
  -fdata-sections
  -fno-builtin
  -DICACHE_FLASH
  -DLWIP_OPEN_SRC
  -DOPENSDK
  -DTCP_MSS=536
  -DLWIP_FEATURES=0
  -DLWIP_IPV6=0
  -DMAIN_MHZ="$MAIN_MHZ"
  -DFLASH_MHZ="${FLASH_MHZ:-80}"
  -DMINESPCLONE_NONOS=1
  -DMINESPCLONE_IRAM_TIER="$IRAM_TIER"
  -I"$NONOS_SDK_DIR/include"
  -I"$NONOS_SDK_DIR/lwip2/include"
)

echo "[nonos8266] SDK: $NONOS_SDK_DIR ($SDK_VER_DIR, lib$LWIP_LIB)"
echo "[nonos8266] Preprocessing linker scripts (4M2M, vt=flash, IRAM=${IRAM_CAP} B)..."
"$CC" -CC -E -P -x c "${VTABLE_FLAGS[@]}" "${MMU_FLAGS[@]}" \
  "$NONOS_SDK_DIR/ld/eagle.flash.4m2m.ld" \
  -o "$OUT_DIR/local.eagle.flash.ld"
"$CC" -CC -E -P "${VTABLE_FLAGS[@]}" "${MMU_FLAGS[@]}" \
  "$NONOS_SDK_DIR/ld/eagle.app.v6.common.ld.h" \
  -o "$OUT_DIR/local.eagle.app.v6.common.ld"
# V64ap: IRAM tiers. Template instances (GCC drops section attributes on templates) are listed in
# firmware/minespclone/iram_tier2.ld; the file goes into the SDK's IRAM .text output section, which the linker
# fills before .irom0.text, so those functions leave flash.
: > "$OUT_DIR/iram_tiers_local.ld"
if [ "$IRAM_TIER" -ge 2 ]; then cat "$ROOT_DIR/firmware/minespclone/iram_tier2.ld" >> "$OUT_DIR/iram_tiers_local.ld"; fi
awk 'BEGIN{done=0} !done && /} *>iram1_0_seg/ {print "    INCLUDE iram_tiers_local.ld"; done=1} {print}' \
  "$OUT_DIR/local.eagle.app.v6.common.ld" > "$OUT_DIR/local.eagle.app.v6.common.ld.tmp"
mv "$OUT_DIR/local.eagle.app.v6.common.ld.tmp" "$OUT_DIR/local.eagle.app.v6.common.ld"

echo "[nonos8266] Compiling nonos_boot.c (MAIN_MHZ=${MAIN_MHZ})..."
"$CC" "${COMMON_FLAGS[@]}" -std=gnu11 \
  -I"$NONOS_DIR/shim" \
  -c "$NONOS_DIR/nonos_boot.c" \
  -o "$OUT_DIR/nonos_boot.c.o"

echo "[nonos8266] Compiling upstream LittleFS v2.9.3 (lfs.c, lfs_util.c)..."
LFS_FLAGS=(-DLFS_NO_DEBUG -DLFS_NO_WARN -DLFS_NO_ERROR -DLFS_NO_ASSERT)
"$CC" "${COMMON_FLAGS[@]}" "${LFS_FLAGS[@]}" -std=gnu11 \
  -c "$NOSDK_DIR/littlefs/lfs.c" \
  -o "$OUT_DIR/lfs.c.o"
"$CC" "${COMMON_FLAGS[@]}" "${LFS_FLAGS[@]}" -std=gnu11 \
  -c "$NOSDK_DIR/littlefs/lfs_util.c" \
  -o "$OUT_DIR/lfs_util.c.o"

echo "[nonos8266] Compiling main.cpp (real firmware + NONOS Wi-Fi + raw lwIP + HSPI ST7735)..."
"$CXX" "${COMMON_FLAGS[@]}" \
  -std=gnu++17 \
  -fno-exceptions \
  -fno-rtti \
  -fno-threadsafe-statics \
  -I"$NONOS_DIR/shim" \
  -I"$NOSDK_DIR/shim" \
  -I"$ROOT_DIR/firmware/minespclone" \
  -c "$NONOS_DIR/main.cpp" \
  -o "$OUT_DIR/main.cpp.o"

echo "[nonos8266] Linking minespclone_nonos.elf..."
"$CC" -Os -nostdlib -mlongcalls -Wl,--no-check-sections -Wl,--gc-sections \
  -u app_entry -Wl,-static \
  -Wl,-Map="$OUT_DIR/minespclone_nonos.map" \
  -L"$OUT_DIR" \
  -L"$NONOS_SDK_DIR/ld" \
  -L"$NONOS_SDK_DIR/lib" \
  -L"$NONOS_SDK_DIR/lib/$SDK_VER_DIR" \
  -L"$NONOS_SDK_DIR/libc/xtensa-lx106-elf/lib" \
  -Wl,--defsym=ets_post=0x40000e24 \
  -Wl,--wrap=spi_flash_read \
  -u _printf_float \
  -T "$OUT_DIR/local.eagle.flash.ld" \
  -Wl,--start-group \
    "$OUT_DIR/nonos_boot.c.o" \
    "$OUT_DIR/main.cpp.o" \
    "$OUT_DIR/lfs.c.o" \
    "$OUT_DIR/lfs_util.c.o" \
    -lhal -lphy -lpp -lnet80211 -l"$LWIP_LIB" -lwpa -lcrypto -lmain \
    -lwps -lespnow -lsmartconfig -lairkiss -lwpa2 \
    -lm -lc -lgcc \
  -Wl,--end-group \
  -o "$OUT_DIR/minespclone_nonos.elf"

sym_addr() {
  local sym="$1"
  local hex
  hex="$("$NM" -n "$OUT_DIR/minespclone_nonos.elf" | awk -v s="$sym" '$3 == s {print $1; exit}')"
  printf "%d" "0x${hex:-0}"
}

TEXT_START=$(sym_addr _text_start)
TEXT_END=$(sym_addr _text_end)
DATA_START=$(sym_addr _data_start)
DATA_END=$(sym_addr _data_end)
RODATA_START=$(sym_addr _rodata_start)
RODATA_END=$(sym_addr _rodata_end)
BSS_START=$(sym_addr _bss_start)
BSS_END=$(sym_addr _bss_end)
HEAP_START=$(sym_addr _heap_start)
IROM_START=$(sym_addr _irom0_text_start)
IROM_END=$(sym_addr _irom0_text_end)

IRAM_USED=$((TEXT_END - TEXT_START))
DATA_USED=$((DATA_END - DATA_START))
RODATA_USED=$((RODATA_END - RODATA_START))
BSS_USED=$((BSS_END - BSS_START))
STATIC_DRAM=$((HEAP_START - 0x3FFE8000))
HEAP_END=$((0x3FFFC000))
FREE_HEAP=$((HEAP_END - HEAP_START))
STACK_RES=$((0x40000000 - HEAP_END))
IROM_USED=$((IROM_END - IROM_START))

echo ""
echo "=== Minespclone nonos8266 Build Summary (MAIN_MHZ=${MAIN_MHZ}, Wi-Fi + lwIP2) ==="
printf "  IRAM  (.text):       %6d / %d B  (%.1f%%)\n" "$IRAM_USED" "$IRAM_CAP" "$(awk "BEGIN{printf \"%.1f\", $IRAM_USED*100/$IRAM_CAP}")"
printf "  DRAM  (static):      %6d / 81920 B  (.data=%d, .rodata=%d, .bss=%d)\n" "$STATIC_DRAM" "$DATA_USED" "$RODATA_USED" "$BSS_USED"
printf "  DRAM  (free heap):   %6d B (%.2f KiB)  [ETS/ROM+stack: %d B above 0x3FFFC000]\n" "$FREE_HEAP" "$(awk "BEGIN{printf \"%.2f\", $FREE_HEAP/1024}")" "$STACK_RES"
printf "  IROM  (.irom0.text): %6d / 1044464 B (%.1f KiB)\n" "$IROM_USED" "$(awk "BEGIN{printf \"%.1f\", $IROM_USED/1024}")"
echo "  ELF: $OUT_DIR/minespclone_nonos.elf"

# Flash image: eboot + app in one .bin at 0x0, the same way CI builds it (.github/workflows/static.yml).
# The linker script puts .irom0.text at flash 0x1010, right behind eboot, so esptool's elf2image cannot be used:
# its RAM-segment file at 0x0 runs past 0x1010 and overlaps the IROM file.
ESP8266_CORE_DIR="${ESP8266_CORE_DIR:-$(cd "$NONOS_SDK_DIR/../.." && pwd)}"
ELF2BIN="$ESP8266_CORE_DIR/tools/elf2bin.py"
EBOOT="$ESP8266_CORE_DIR/bootloaders/eboot/eboot.elf"
CC_PATH="$(command -v "$CC" || true)"
if [ -f "$ELF2BIN" ] && [ -f "$EBOOT" ] && [ -n "$CC_PATH" ]; then
  echo "[nonos8266] Generating flash image via elf2bin.py (eboot + app, flash ${FLASH_MHZ:-80} MHz)..."
  rm -f "$OUT_DIR"/minespclone_nonos-0x*.bin
  python3 "$ELF2BIN" --eboot "$EBOOT" --app "$OUT_DIR/minespclone_nonos.elf" \
    --flash_mode dio --flash_freq "${FLASH_MHZ:-80}" --flash_size 4M \
    --path "$(dirname "$CC_PATH")" --out "$OUT_DIR/minespclone_nonos.bin"
  echo "  Flash with: esptool --chip esp8266 write-flash 0x00000 $OUT_DIR/minespclone_nonos.bin"
else
  echo "[nonos8266] Skipping flash image: elf2bin.py or eboot.elf not found under $ESP8266_CORE_DIR (set ESP8266_CORE_DIR)."
fi
