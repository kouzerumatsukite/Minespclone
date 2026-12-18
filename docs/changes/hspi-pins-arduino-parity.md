---
title: Bare-metal HSPI pins set up like the Arduino core
summary: nosdk8266 / nonos8266 set GPIO12..14 for HSPI the same way as the core's pinMode(SPECIAL) (open-drain off, GPIO output enable off, whole IOMUX register, so pull-down and sleep bits are cleared too) and clear IO_MUX_CONF bit 9 as SPIClass::setClockDivider. Fix for the weak SCK in the owner's capture; not compiled or flashed.
---
After VNEXT-1 (the Arduino-style SPI1CLK search) the owner's new capture (10 MHz, SPI, bare-metal build) still showed
a weak, irregular SCK. The analysis of that capture next to the Arduino ESP8266 10 MHz capture:

- **The bus does run at 10 MHz.** The data lines (SDA = MOSI, SCL = MISO in the dual-SPI transport) change at exactly
  the same intervals as on Arduino (SCL change spacing 5 / 2 / 3 / 4 samples at 24 MS/s in both, same counts per ms),
  a plane burst takes 2.87 ms in both, and the gaps between FIFO chunks are 3.5–3.6 µs in both. Only the SCK pin
  looks different: 36 % duty and runs of missing pulses, which is an electrical problem on that one pin.
- **Pin setup.** `SPI.begin()` in `nosdk8266/shim/SPI.h` and `hspiInit()` in `nosdk8266/shim/LovyanGFX.hpp` only
  swapped the IOMUX function bits (`& ~0x1B0`). The core's `pinMode(pin, SPECIAL)` also clears the GPIO pad driver
  (open-drain) bit in `GPC(pin)`, clears the GPIO output enable, and writes the IOMUX register whole, clearing the
  pull-down (bit 6) and the sleep bits. New `nosdk_pin_function()` in both shims' `Arduino.h` does that; HSPI and the
  LovyanGFX shim use it. `SPI.setFrequency()` now also clears IO_MUX_CONF (0x60000800) bit 9 (SPI1 clock = system
  clock) unless 80 MHz is asked for, as `SPIClass::setClockDivider` does.
- **"Timing discrepancy" in plane times.** Arduino: plane bursts start 10.00 ms apart (3.93 ms after a park). Bare-metal:
  13.45 ms (3.27 / 3.92 ms). The decoded commands differ too (Arduino `81 64`, bare-metal `81 80`), so the two
  builds were running different grey settings (`/oled2.cfg` is per filesystem). Not changed here: compare the
  `[OLED2]` settings lines of both builds before treating it as a clock problem.

## Validation
- host: `g++ -fsyntax-only` of `SPI.h` and `LovyanGFX.hpp` through the nosdk8266 shim (only 64-bit pointer-cast warnings).
- firmware compile: not run here (no ESP8266 toolchain); CI Pages build compiles on merge.
- hardware: not flashed. Re-capture SCK at 10 MHz on both bare-metal builds.

## Plane time and float logs (owner's nonos8266 boot log)
- The nonos8266 session line says `plane time 13500 us`, and the capture's plane bursts start 13.45 ms apart, so
  the bare-metal build honours its own saved setting (13.5 ms, contrast 255/128/64/32); Arduino's capture (10.00 ms,
  contrast 81 64) came from a different `/oled2.cfg`. No timing code change.
- The `[OLED2] I2C 2-bit:  planes/s ( full cycles/s)` lines were empty: newlib drops `%f` unless `_printf_float` is
  linked, which the Arduino core does with `-u _printf_float`. `nonos8266/build-nonos.sh` / `.bat` now link it too.
