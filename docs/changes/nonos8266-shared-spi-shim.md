---
title: Fix the nonos8266 build after the nosdk8266 HSPI change
summary: nonos8266 failed to compile from V64m (Pages deploy skipped) because it shares nosdk8266/shim/SPI.h and LovyanGFX.hpp, which pulled in nosdk8266's Arduino.h. nonos8266 now has the SPI1 register map, nosdk_periph_mhz and nosdk_spi_clk_reg; SPI.h includes <Arduino.h>. Compiles; not run on hardware.
---
Since V64m (PR 37) the `Build nonos8266` job in the Pages workflow failed, and `deploy` needs every build
job, so Pages stopped deploying. `nonos8266/build-nonos.sh` puts `nonos8266/shim` and then
`nosdk8266/shim` on `-I`; nonos8266 has no `SPI.h` or `LovyanGFX.hpp` of its own, so it uses nosdk8266's.
PR 37 made those depend on nosdk8266's `Arduino.h`:

- `nosdk8266/shim/SPI.h` did `#include "Arduino.h"`, and a quoted include looks in the including file's
  own directory first, so it pulled in `nosdk8266/shim/Arduino.h` next to nonos8266's own: redefinition
  errors for `timer1_*`, `pgm_read_*` and more.
- `LovyanGFX.hpp` calls `nosdk_periph_mhz` and `nosdk_spi_clk_reg()`, which only nosdk8266's `Arduino.h` had.

Fix:
- `nosdk8266/shim/SPI.h`: `#include <Arduino.h>`, so each build gets the `Arduino.h` first on its `-I` path.
  The nosdk8266 build only has its own shim directory, so it is unchanged (same code, differs from the
  previous build only in the embedded build timestamp).
- `nonos8266/shim/Arduino.h`: the SPI1 register map as in nosdk8266 (`SPI1CLK` was `0x114`, which is
  `SPI1C2`; it is `0x118`), `SPILMISO`, `nosdk_periph_mhz` (80, the APB clock at 80 and 160 MHz on the NONOS
  SDK) and `nosdk_spi_clk_reg()` (same divider search).
- `timer1_*` stay empty stubs on nonos8266, so the grey OLED's double-buffered SPI path still only runs on
  nosdk8266; a real FRC1 ISR on the NONOS SDK is separate work.

## Validation
- Level 5: `nonos8266/build-nonos.sh` at 160 and 80 MHz with the Arduino-ESP8266 3.1.2 NONOS SDK and the
  3.1.0-gcc10.3 toolchain: failed with the CI errors before, links after (160 MHz: text 695260, data 2500, bss 34680).
- `nosdk8266/build-nosdk.sh` at 160, 80 and 52 MHz with the CI toolchain (`gcc-xtensa-lx106` + picolibc)
  still builds; the 160 MHz image matches the previous one except for the build timestamp.
- Not run on hardware or in an emulator. nonos8266 has never been flashed.
