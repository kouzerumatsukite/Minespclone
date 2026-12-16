# V63hq — nosdk8266 links again (`__umulsidi3` ROM trampoline)

**Timestamp:** 2026-12-16 20:00 WITA (UTC+08:00)

## Problem
On main after PR 25 (V63ho), `MAIN_MHZ=160 ./nosdk8266/build-nosdk.sh` compiled every file but failed to link with
`dangerous relocation: call0: call target out of range: __umulsidi3`. The calls come from Debian's
`picolibc-xtensa-lx106-elf` (built without `-mlongcalls`): `calloc` (`mul_overflow.h`), tinystdio `vfscanf` /
`conv_flt.c` and the ryu float code. `nosdk8266/ld/rom_addresses.ld` already gave the ROM address
(`__umulsidi3 = 0x4000dcf0`), but `nosdk8266/rom_trampolines.S` had no trampoline for it, so the `call0` from
`.irom0.text` (0x4021xxxx) tried to reach mask ROM (0x4000xxxx) directly.

## Change
One line in `nosdk8266/rom_trampolines.S`, next to `__umodsi3`:

```
ROM_TRAMP __umulsidi3,   0x4000dcf0
```

The trampoline is the same two-instruction `movi a8, addr; jx a8` tail call as the others, placed in
`.irom0.text` within `call0` range of picolibc. `nm` shows `__umulsidi3` at `0x402102d8`.

The nosdk8266 README's host test command also failed to link since the move to LittleFS v2.9.3; it now compiles
`littlefs/lfs.c` and `lfs_util.c` with the test.

Docs corrected: the root README, `nosdk8266/README.md`, the V63ho note and its changelog entry still described a custom `NosdkFlashFS` (ping-pong CRC32 superblocks, 64-entry FAT, 8 KiB `.bss`). That was an earlier draft; the committed code is upstream LittleFS v2.9.3, and the FlashFS code is not in the repository or the V63ho patch. The docs now describe LittleFS, and the V63ho memory figures are marked as measured on an earlier build.

`MINESPCLONE_VERSION` is now V63hq (it was still V63hk on main after PR 25). V63hp is taken by open PR 24.

## Build summary (`MAIN_MHZ=160`, Ubuntu 24.04, `gcc-xtensa-lx106`, `picolibc-xtensa-lx106-elf` 1.8.6-2)
- IRAM (`.text`): 3,388 / 32,768 B (10.3%)
- DRAM (`.data + .bss`): 9,552 / 81,920 B (`.data` = 976 B, `.bss` = 8,576 B)
- DRAM free heap: 66,224 B (64.67 KiB), 6 KiB stack reserved
- IROM (`.irom0.text`): 352,000 / 983,040 B (343.8 KiB)

## Verification
- **Source written:** one trampoline line, README test command, docs (LittleFS described instead of `NosdkFlashFS`).
- **Host tests:** `bash tests/ui/run.sh` passes; `nosdk8266/test_flash_fs.cpp` passes with LittleFS v2.9.3.
- **Firmware compile (nosdk8266 Xtensa):** compiles and links to `minespclone_nosdk.elf` at 160 MHz (cloud build).
- **Arduino ESP8266 firmware compile, runs on hardware, validated on hardware:** not done; the nosdk8266 ELF has never been flashed.
