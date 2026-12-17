# V63hu — GitHub Pages firmware builds fixed

**Timestamp:** 2026-12-17 15:30 WITA (UTC+08:00)
**Based on:** V63hs (main at 3a5031a). V63ht is open PR 27 (texture cache), so this takes the next number.

## Why

The two V63hs pushes (4400996, 3a5031a) both failed the "Deploy static content to Pages" workflow, so the deploy job was skipped and the live site kept the V63hr build from the PR 24 merge.

| Job | Error |
|---|---|
| Build nonos8266 (80 & 160 MHz) | `./nonos8266/build-nonos.sh: Permission denied` (exit 126): the script was committed as mode 100644 |
| Build arduino_esp32 (240 MHz) | `device_platform.h:529: 'STORAGE_OP_RMDIR' is not a member of 'MinespcloneDiag'` |

## Changes

- `nonos8266/build-nonos.sh`: git mode 100755.
- `nonos8266/nonos_boot.c`:
  - the local `extern void uart_div_modify(uint8_t, uint32_t)` is removed. `user_interface.h` already declares it with the SDK's `uint32` (`unsigned int`), and the xtensa toolchain's `uint32_t` is `long unsigned int`, so the two declarations conflicted.
  - `ICACHE_RODATA_ATTR` is defined (as `section(".irom.text")`, the same as the toolchain's `sys/pgmspace.h`) when the SDK headers leave it undefined; `nonos_boot.c` does not include `pgmspace.h`.
- `firmware/minespclone/device_diagnostics.h`: the stub `StorageOperation` enum used off the ESP8266 gains `STORAGE_OP_RMDIR = 14`, matching the ESP8266 enum.

## Checks

- With the SDK headers of esp8266 core 3.1.2 (the version the workflow installs), `nonos_boot.c` now compiles; before, it stopped on the two errors above. The rest of the nonos8266 build needs the Arduino xtensa toolchain's newlib (`sys/pgmspace.h`, `*_P` string functions), which this check did not have, so the full nonos8266 and ESP32 builds are confirmed only by the Pages workflow after merge.
- Every `MinespcloneDiag::` name used outside ESP8266-only code is now present in the non-ESP8266 stub.
- Host tests: see the PR.
