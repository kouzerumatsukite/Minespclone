---
title: Bare-metal SPI clock matches Arduino; nonos8266 Timer1
summary: nosdk8266 / nonos8266 SPI1CLK now computed like the Arduino core (50 % SCK duty instead of 27 %); nonos8266 gets a real FRC1 Timer1 so grey OLED "SPI Async" runs. Capture-analysed, not compiled or flashed.
---
The owner's logic-analyzer captures (`all-capture.zip`, 24 MS/s, SCK on the HSPI header, 5 and 10 MHz,
80 / 160 MHz CPU, SPI and SPI Async, Arduino ESP8266 vs nosdk8266 vs nonos8266) showed:

- **SCK duty**: Arduino ESP8266 holds SCK at 50 % (0.50 / 0.51). nosdk8266 and nonos8266 both measured 27 %
  at every setting, so the "weak / noisy" SCK was a duty-cycle problem (high pulses ~1 sample wide at 24 MS/s),
  not noise. Cause: `nosdk_spi_clk_reg()` wrote CLKCNT_H = N/2-1, CLKCNT_L = N-1 with the largest N. The Arduino core
  (`SPIClass::setFrequency`) uses the smallest N that gives the exact frequency, CLKCNT_L = (N+1)/2 and CLKCNT_H = 0.
  `nosdk_spi_clk_reg()` in both `nosdk8266/shim/Arduino.h` and `nonos8266/shim/Arduino.h` is now that same search
  (checked on the host against the formula: 80/2, 80/8, 80/16, 80/200 give 1001/…/1001 fields with H=0, L=1; the
  frequency is unchanged). The TFT clock in `nosdk8266/shim/LovyanGFX.hpp` uses the same function.
- **Timing between builds**: with the duty fixed the only left difference is the inter-chunk gap. At 160 MHz the gap
  between FIFO chunks is 4 µs in all three builds (759/767 gaps in Arduino, 759/785 nonos, 760/791 nosdk); at 80 MHz
  Arduino 7 µs, nosdk 6–7 µs, nonos 6 µs. Arduino ESP8266 is treated as the reference for these numbers.
- **nonos8266 SPI Async**: the capture has no SCK activity at all (`SPI Async` rows: 2 lines, 0 rising edges).
  `timer1_*()` in `nonos8266/shim/Arduino.h` were empty stubs. They now call new FRC1 Timer1 functions in
  `nonos8266/nonos_boot.c` (same registers as `nosdk8266/nosdk_boot.c`: ISR via `ets_isr_attach(9, …)`, TEIE in DPORT).

## Validation
- host: divider search compiled and checked against the core's formula for 11 divisors.
- firmware compile: not run here (no ESP8266 toolchain in the cloud container); CI Pages build will compile it.
- hardware: not flashed. Re-capture SCK duty (expect ~50 %) and the nonos8266 SPI Async run.
