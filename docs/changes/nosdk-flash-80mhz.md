---
title: Bare-metal 80 MHz flash clock sets the missing IO_MUX bit
summary: nosdk8266 and nonos8266 now set IO_MUX bit 8 with the 80 MHz SPI0 clock (and clear it for 40 MHz); without it every flash read returned garbage on a real board and nosdk8266 crashed at its first flash instruction.
---
`FLASH_MHZ=80` (the default since V64ad) wrote only SPI0 CLOCK = `0x80000000`. The ESP8266 also needs IO_MUX
`0x60000800` bit 8 (`SPI0_CLK_EQU_SYSCLK`), which Espressif's `esp_spi_flash_init()` sets for 80 MHz and clears for
every other divider. `nosdk_set_flash_clock()` and `nonos_set_flash_clock()` now do the same. `FLASH_MHZ` below 40 still
leaves the ROM's clock alone.

Found with the power-cut test image (#125, 2026-12-24 WITA): on 4 boots of the owner's board about 99.7 % of program
words read at 80 MHz were wrong without the bit and none with it. 20 and 40 MHz were correct.

nonos8266 with an 80 MHz image header probably worked already: the SDK sets the bit itself (seen in the emulator).

## Validation
- hardware (owner's ESP8266, 2026-12-24 WITA): nosdk8266 at CPU 160 MHz, flash 80 MHz boots to the main menu and mounts
  LittleFS. Saving and reloading a world (writes and erases at 80 MHz) not tested yet; nonos8266 not flashed
- firmware compile: nosdk8266 (160 MHz, flash 80 and 40) and nonos8266 (160 MHz, flash 80)
- emulator: all three boot. espemu does not model the bit, so a local copy was changed to return zeros at 80 MHz without
  it: the old nosdk8266 build then stops with exception 0 at its first flash instruction, the new one boots
