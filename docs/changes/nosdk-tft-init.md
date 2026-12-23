---
title: Bare-metal TFT set up the same way as on Arduino
summary: the ST7735 works on nosdk8266 and nonos8266 on a real board. The HSPI clock register ended up 0 after boot, so the TFT got 80 MHz instead of 40 and stayed white; the reset pin (GPIO16), start-up commands, rotation and memory offsets now also match the Arduino build.
---
The owner's 128x128 ST7735 stayed blank on nosdk8266 while the Arduino build showed the menu. Compared with the Arduino
core and LovyanGFX, the bare-metal shims differed in six ways:

- `pinMode(16)` had the values of two registers swapped, so GPIO16 (TFT reset) kept the deep-sleep wake function and was
  never switched to GPIO.
- The ST7735 got no power, frame-rate, VCOM or gamma commands, and shorter waits.
- `setRotation()` used other MADCTL values (upside down for rotation 2).
- The panel's memory offsets (2, 31) were ignored, so the picture was shifted.
- IO_MUX_CONF (0x205 from the boot ROM; 0 on the Arduino build) and the unused HSPI registers stayed as the ROM left them.
- The first HSPI setup after boot left the clock register at 0, so the TFT was driven at 80 MHz instead of 40. This is what
  kept the screen white. The shim now sets HSPI up at 1 MHz, sends one byte with CS high, sets it up again, sends the
  start-up commands at 1 MHz and then switches to 40 MHz.

The exact trigger is open: the shim cleared SPI_CTRL after setting the clock (Arduino clears it before), and it wrote the
40 MHz value straight over the boot ROM's. Both fit the board results, and the new order avoids both.

The other five now follow the Arduino build, and so do the HSPI user, control and pin registers.

## Validation
- firmware compile: nosdk8266 (160 MHz, flash 80 and 40) and nonos8266 (160 MHz, flash 80)
- emulator (espemu, ST7735 with real memory offsets): the start-up commands are the same as the Arduino build's, and the
  menu is upright and in place on all three. Before, it was upside down, shifted and partly noise. espemu does not model
  the GPIO16 pad function, so the emulator cannot show whether that caused the blank screen
- hardware (owner's board, 128x128 ST7735, 2026-12-24): the TFT works on both nosdk8266 and nonos8266 (160 MHz, flash 80).
  Without the clock change it stayed white. In the TFT-only tests, every failing step whose registers were logged had the
  clock register at 0, and 512 bits took 6.8 us in failing steps against 13.1 us at 40 MHz
- not covered: the owner reports that serial control does not work on these builds; that is handled separately
