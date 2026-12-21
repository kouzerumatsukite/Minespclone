#!/usr/bin/env python3
"""Wrap a nosdk32 app image (@ 0x10000) into a 4 MB merged ESP32 flash image (@ 0x00000)
for emulators (esp-emu, esp32sim, QEMU) or full-chip flashing.

Usage:
  # Using bootloader + partition table extracted from an existing merged factory .bin:
  python3 platforms/nosdk32/make-merged-bin.py \
    --app platforms/nosdk32/build/minespclone_nosdk32.bin \
    --from-factory web/prebuilt/minespclone_esp32_core2_240mhz.bin \
    --out platforms/nosdk32/build/minespclone_nosdk32_merged_4mb.bin

  # Or using explicit bootloader.bin and partitions.bin:
  python3 platforms/nosdk32/make-merged-bin.py \
    --app platforms/nosdk32/build/minespclone_nosdk32.bin \
    --bootloader path/to/bootloader.bin \
    --partitions path/to/partitions.bin \
    --boot-app0 path/to/boot_app0.bin \
    --out platforms/nosdk32/build/minespclone_nosdk32_merged_4mb.bin
"""
import argparse
from pathlib import Path

BOOTLOADER_OFF = 0x01000
PARTITIONS_OFF = 0x08000
BOOT_APP0_OFF  = 0x0E000
APP_OFF        = 0x10000
DEFAULT_FLASH_SIZE = 4 * 1024 * 1024


def main() -> int:
    ap = argparse.ArgumentParser(description="Build a 4 MB merged ESP32 flash image for nosdk32.")
    ap.add_argument("--app", required=True, type=Path, help="nosdk32 app .bin (linked for 0x10000)")
    ap.add_argument("--from-factory", type=Path, help="Existing merged ESP32 factory .bin (supplies 0x1000..0xFFFF)")
    ap.add_argument("--bootloader", type=Path, help="ESP32 bootloader.bin (placed at 0x1000)")
    ap.add_argument("--partitions", type=Path, help="ESP32 partitions.bin (placed at 0x8000)")
    ap.add_argument("--boot-app0", type=Path, help="Optional boot_app0.bin (placed at 0xE000)")
    ap.add_argument("--flash-size-mb", type=int, default=4, choices=(2, 4, 8, 16), help="Output padded flash size in MB")
    ap.add_argument("--out", required=True, type=Path, help="Output merged .bin path")
    args = ap.parse_args()

    if not args.app.is_file():
        raise SystemExit(f"App image not found: {args.app}")
    app = args.app.read_bytes()
    if len(app) < 4 or app[0] != 0xE9:
        raise SystemExit(f"App image does not start with ESP32 magic byte 0xE9: {args.app}")

    flash_size = args.flash_size_mb * 1024 * 1024
    if APP_OFF + len(app) > flash_size:
        raise SystemExit(f"App image ({len(app)} B) overflows {args.flash_size_mb} MB flash at 0x{APP_OFF:X}")

    img = bytearray(b"\xff" * flash_size)

    if args.from_factory:
        if not args.from_factory.is_file():
            raise SystemExit(f"Factory image not found: {args.from_factory}")
        fac = args.from_factory.read_bytes()
        if len(fac) < APP_OFF:
            raise SystemExit(f"Factory image too small ({len(fac)} B < {APP_OFF} B)")
        if fac[BOOTLOADER_OFF] != 0xE9:
            raise SystemExit(f"No valid bootloader magic (0xE9) at 0x{BOOTLOADER_OFF:X} in {args.from_factory}")
        img[BOOTLOADER_OFF:APP_OFF] = fac[BOOTLOADER_OFF:APP_OFF]
    else:
        if not args.bootloader or not args.partitions:
            raise SystemExit("Pass either --from-factory OR both --bootloader and --partitions.")
        bl = args.bootloader.read_bytes()
        pt = args.partitions.read_bytes()
        if BOOTLOADER_OFF + len(bl) > PARTITIONS_OFF:
            raise SystemExit(f"bootloader.bin too large ({len(bl)} B)")
        if PARTITIONS_OFF + len(pt) > BOOT_APP0_OFF:
            raise SystemExit(f"partitions.bin too large ({len(pt)} B)")
        img[BOOTLOADER_OFF:BOOTLOADER_OFF + len(bl)] = bl
        img[PARTITIONS_OFF:PARTITIONS_OFF + len(pt)] = pt
        if args.boot_app0:
            ba = args.boot_app0.read_bytes()
            if BOOT_APP0_OFF + len(ba) > APP_OFF:
                raise SystemExit(f"boot_app0.bin too large ({len(ba)} B)")
            img[BOOT_APP0_OFF:BOOT_APP0_OFF + len(ba)] = ba

    img[APP_OFF:APP_OFF + len(app)] = app
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_bytes(img)
    print(f"Wrote {args.out} ({len(img)} B, app {len(app)} B @ 0x{APP_OFF:X})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
