---
title: nosdk32 SPIRead ROM address fix
summary: nosdk32 linked SPIRead to 0x40062e60 (esp_rom_spiflash_write_encrypted_disable), so every LittleFS read returned the address instead of data and LittleFS never mounted ("Flash offline"). Now 0x40062ed8 (esp_rom_spiflash_read). Found in esp-emu; not on hardware yet.
---
`nosdk32/ld/rom_addresses.ld` had `SPIRead = 0x40062e60`. In ESP-IDF v4.4.7
`esp32.rom.ld` that address is `esp_rom_spiflash_write_encrypted_disable`; `esp_rom_spiflash_read`
(`SPIRead`) is `0x40062ed8` (`esp32.rom.spiflash.ld`). With the wrong address every
`nosdk_flash_read()` returned a non-zero value (the flash address itself), so LittleFS mount and
format failed, the boot showed `[FLASH] ERROR | Flash offline`, and new worlds were refused
("LittleFS is unavailable"). The other ROM addresses (`SPIWrite` 0x40062d50, `SPIEraseSector`
0x40062ccc, `ets_printf`, `ets_delay_us`, `software_reset`) match the IDF linker files.

## Validation
- nosdk32 builds at 240/160/80 MHz (level 5).
- esp-emu 1.6.0 (emulator, not hardware): probe reads of 0x1000 / 0x10000 / 0x200000 return the
  bootloader header, the app header and erased flash, `rc=0`.
- Still open, emulator only: esp-emu's intercepted `SPIWrite` stores `0x00000002` (the flash
  status register with WEL set) in the first 32-bit word of every write, so `lfs_format` still
  fails in the emulator. Unknown whether real ROM/hardware does the same; the first hardware flash
  answers it (a working `/w0` save means it doesn't). With a LittleFS image pre-formatted on the host
  and placed at 0x200000, worlds start in esp-emu (initial save fails, play continues in RAM).
- No hardware.
