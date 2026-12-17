---
title: nosdk32 SPIRead ROM address fix, LittleFS/EEPROM from the partition table
summary: nosdk32 linked SPIRead to 0x40062e60 (esp_rom_spiflash_write_encrypted_disable), so every LittleFS read returned the address instead of data and LittleFS never mounted ("Flash offline"). Now 0x40062ed8 (esp_rom_spiflash_read). LittleFS and EEPROM now come from the ESP32 partition table (default, huge_app, custom). Checked in esp-emu; not on hardware yet.
---
`nosdk32/ld/rom_addresses.ld` had `SPIRead = 0x40062e60`. In ESP-IDF v4.4.7
`esp32.rom.ld` that address is `esp_rom_spiflash_write_encrypted_disable`; `esp_rom_spiflash_read`
(`SPIRead`) is `0x40062ed8` (`esp32.rom.spiflash.ld`). With the wrong address every
`nosdk_flash_read()` returned a non-zero value (the flash address itself), so LittleFS mount and
format failed, the boot showed `[FLASH] ERROR | Flash offline`, and new worlds were refused
("LittleFS is unavailable"). The other ROM addresses (`SPIWrite` 0x40062d50, `SPIEraseSector`
0x40062ccc, `ets_printf`, `ets_delay_us`, `software_reset`) match the IDF linker files.

## LittleFS and EEPROM location from the partition table
LittleFS was fixed at 0x200000..0x3F7FFF and EEPROM at 0x3FB000 (the ESP8266 layout). On ESP32 that
lands inside app1 with Arduino `default.csv` and inside app0 with `huge_app.csv`, and it ignored the
`spiffs` partition Arduino-ESP32 uses. `nosdk32_partitions_init()` (`nosdk32_boot.c`) now reads the
partition table at 0x8000 at boot, before constructors run:
- LittleFS: the first data partition of subtype `spiffs` (0x82) or `littlefs` (0x83), whole size.
- EEPROM sector: a data partition labelled `eeprom` if there is one, else the first sector of the
  `coredump` partition, else the last sector of the LittleFS partition (which then loses one block).
- No usable table: the old fixed layout.
Partitions must be 4 KB aligned, at or above 0x10000 and inside the chip size the ROM reports.
Boot prints e.g. `[nosdk32] LittleFS 0x310000, 224 blocks (896 KB); EEPROM 0x3f0000; partition table, EEPROM in coredump`.
`FS.h`, `EEPROM.h` and `Arduino.h` in `nosdk32/shim/` use the runtime values. The prebuilt nosdk32
image is only an app at 0x10000, so the table already on the board decides the layout.

## Validation
- nosdk32 builds at 240/160/80 MHz (level 5).
- esp-emu 1.6.0 (emulator, not hardware): probe reads of 0x1000 / 0x10000 / 0x200000 return the
  bootloader header, the app header and erased flash, `rc=0`.
- Still open, emulator only: esp-emu's intercepted `SPIWrite` stores `0x00000002` (the flash
  status register with WEL set) in the first 32-bit word of every write, so `lfs_format` still
  fails in the emulator. Unknown whether real ROM/hardware does the same; the first hardware flash
  answers it (a working `/w0` save means it doesn't). With a LittleFS image pre-formatted on the host
  and placed at 0x200000, worlds start in esp-emu (initial save fails, play continues in RAM).
- Partition tables in esp-emu (240 MHz build, LittleFS pre-formatted at the matching offset):
  Arduino `default.csv` -> LittleFS 0x290000, 352 blocks, EEPROM 0x3F0000 (coredump);
  `huge_app.csv` -> 0x310000, 224 blocks, EEPROM 0x3F0000; custom table (factory app, `eeprom`
  0x100000, `littlefs` 0x83 at 0x101000, 512 KB) -> 0x101000, 128 blocks, EEPROM 0x100000. All three
  mount, show the right size in `[FLASH] LittleFS used ...`, start a new world and run at ~10.7 fps.
- No hardware.
