---
title: nosdk8266 SPI and Timer1 for the grey OLED
summary: nosdk8266 shim gets real HSPI setup (SPI.h), the right SPI1CLK address (0x118, also for the TFT) and FRC1 Timer1, so the grey OLED's SPI and SPI async transports run; emulator-checked at 2 and 4 bit, not flashed.
---
The bare-metal `nosdk8266` target compiled the grey OLED's SPI transports, but they could not send anything:

- `nosdk8266/shim/SPI.h` was all no-op stubs. On an OLED-only board (SSD1306 on the SPI header, SDA 13 / SCL 12)
  nothing switched GPIO12/13/14 to HSPI or set the SPI user mode, so `spiLoad()` wrote the FIFO with no effect.
  The log still counted planes ("SPI 4-bit: 128 planes/s") while the panel kept the last I2C frame.
- `SPI1CLK` in `shim/Arduino.h` pointed at `0x60000114`, which is SPI1C2. The Arduino core's `esp8266_peri.h`
  has SPI1CLK at `0x118`. The firmware read back `SPI1CLK 00000000`, and the TFT driver in `shim/LovyanGFX.hpp`
  (`NOSDK_SPI1_CLOCK`) wrote its 20 MHz divider to SPI1C2 as well, so on hardware the TFT clock stayed at
  whatever the boot ROM left.
- `timer1_attachInterrupt` / `timer1_enable` / `timer1_write` / `timer1_disable` were empty, so the SPI async
  transport (Timer1 interrupt per chunk) never ran.

Changes (all in `nosdk8266/`, the shared firmware is untouched):

- `shim/SPI.h`: `begin()` / `end()` / `setFrequency()` / `setDataMode()` / `setBitOrder()` with the same register
  writes as the Arduino core's `SPIClass` (pins 12/13/14 to IOMUX function 2, `SPI1U = MOSI | DUPLEX | SSE`,
  8-bit lengths, `SPI1C` / `SPI1C1` cleared).
- `shim/Arduino.h`: SPI1 register map with the core's offsets (adds `SPI1C`, `SPI1C1`, `SPI1C2`, `SPI1P`);
  `nosdk_spi_clk_reg(hz)` picks the APB / n divider nearest to `hz` with the SDK's field layout (pre, N,
  H = N/2 - 1, L = N - 1); `timer1_*` call the new FRC1 functions and rescale the firmware's 80 MHz ticks
  when the APB runs at another rate.
- `nosdk_boot.c`: `nosdk_periph_mhz` (the APB clock chosen for `MAIN_MHZ`) and FRC1 Timer1 on IRQ 9
  (`ets_isr_attach` / `ets_isr_unmask`), following `core_esp8266_timer.cpp`: `T1C` enable / prescale / edge /
  reload bits, `TEIE` bit 1, interrupt clear in the handler.
- `shim/LovyanGFX.hpp`: TFT clock written to `0x118`; the divider gives 20 MHz or less at every APB clock
  (80 MHz / 4 = the same `0x3043` as before at 80 and 160 MHz; 17.3 MHz at 52, 19.2 MHz at 115 and 173).

Emulator note: `nosdk8266` keeps VECBASE at the ROM, so interrupts enter the ROM's `_UserExceptionVector`
(`0x40000050`), which dispatches through the exception table to `_xtos_l1int_handler` and the `ets_isr_attach`
handlers. The owner's `esp8266-emulator-gui` fork (`946c5d2`) had no entry for that address: the first FRC1
interrupt "returned" to the interrupted code's a0 with PS.EXCM still set and no interrupt came again. A
separate patch for the fork adds the vector (`src/rom.c`, `r_user_vector`). Arduino and NONOS images set their
own VECBASE and are not affected.

Found on the way, not changed: `loop()` runs on the boot ROM's stack (a1 ≈ 0x3FFFFA40), not on the 6 KB the
linker reserves below `_stack_top`; see DEVELOPMENT.md open issues.

## Validation
- source written: yes.
- host tests: `nosdk_spi_clk_reg` (the function from `shim/Arduino.h`) gives the exact divider for all 29
  entries of the SPI clock list at an 80 MHz APB, `0x3043` for 20 MHz, and a TFT clock of 20 MHz or less at
  APB 52 / 80 / 115 / 160 / 173 MHz; `nosdk8266/test_flash_fs.cpp` passes; `sh tests/ui/run.sh` passes.
- firmware compile: `nosdk8266` with Debian `gcc-xtensa-lx106` 13.2 + picolibc for `MAIN_MHZ` 52, 80, 115,
  160, 173, 231 and 320; at 160 MHz IRAM 4,260 B (+348 B: Timer1 write and ISR glue), DRAM `.data` +4 B,
  IROM +1,000 B, free heap 65,216 B. Arduino and `nonos8266` targets not built (no board package here).
- emulator (owner's fork + the vector patch), OLED-only wiring, `--ssd1306-color white`: SPI 2-bit 181
  planes/s (7.1 MB over HSPI, `SPI1CLK 000070C7` = 80 MHz / 8), SPI 4-bit 128 planes/s, SPI async 2-bit and
  4-bit 100 planes/s (the 10 ms plane-time cap), Timer1 ISR entered as often as its trampoline; pictures match
  the I2C ones. Unchanged: all 11 grey demos on I2C, TFT gameplay (12–15 FPS), dual-wiring menu on the OLED.
- runs on hardware: not flashed.

## Review notes (PR review, 2026-12-17 WITA)
- Changed in review: `nosdk_spi_clk_reg` searched upward from the rounded divider with no upper bound, so a clock
  below APB / 524288 (about 152 Hz at 80 MHz) never returned. The start divider is now clamped to 8192 × 64, where
  N = 64 always factors; every other start reaches a factoring divider by 524288 at the latest (checked: every
  hz from 1 to 2000 and a sweep up to the APB clock, at APB 52 / 80 / 115 / 160 / 173 MHz). The firmware's slowest
  request is 400 kHz, so this only guards future callers.
- Checked against the Arduino core 3.1.2 sources: `SPIClass::begin` / `setBitOrder`, SPI1 register offsets,
  `timer1_isr_handler` (one-shot: TEIE bit 1 cleared when neither auto-reload nor level type is set),
  `timer1_enable` / `timer1_write` bit positions, FRC1 IRQ 9, TEIE at DPORT +0x04. `nosdk_iomux_reg` already exists in
  `shim/Arduino.h` (GPIO12/13/14 at IOMUX +0x04 / +0x08 / +0x0C). `nosdk_t1_trampoline`, `nosdk_timer1_write` and
  `oled2::spiTimerIsr` link into IRAM (0x4010xxxx).
- Not changed, open: `setDataMode` does not flip CPHA when CPOL is set as the core does (`CPHA ^= 1`); the firmware
  only uses `SPI_MODE0`, so no effect today. At APB 52 / 115 / 173 MHz the OLED SPI list (exact 80 MHz / n clocks)
  becomes the nearest APB / n and can run up to 8 % faster than asked (26.67 MHz asks give 28.8 MHz at 173); the
  default 10 MHz gives 10.18 MHz at 173. The 64-bit rescale in `timer1_write` pulls `__udivdi3` (flash) at those
  clocks; it is only called at transport start, not from the ISR.
- Re-run in review (cloud): `nosdk8266` compiled for all 7 `MAIN_MHZ` (Ubuntu `gcc-xtensa-lx106` 13.2, 160 MHz:
  IRAM 4,260 B, free heap 65,216 B, same as above); `bash tests/ui/run.sh` passes; emulator: owner's fork HEAD
  `1880373` + the ROM vector patch, OLED-only wiring: SPI 2-bit 181 planes/s, SPI async 2-bit 100, SPI 4-bit 128,
  SPI async 4-bit 99.5, `SPI1CLK 000070C7`, grey bars on the captured OLED. Still emulator only, not flashed.
