---
title: Web flasher compressed transfer
summary: web/flasher.html gets a "Compressed" checkbox (on by default). ESP8266 uploads the esptool flasher stub to RAM then flashes zlib-compressed data (FLASH_DEFL_*); ESP32 uses the ROM's own deflate. Unchecked = raw as before. Not tested on hardware.
---
The ESP8266 ROM has no compressed flashing, so the flasher uploads esptool's legacy stub (v1.11.1, GPL-2.0-or-later, see
web/STUB_LICENSE.md) with MEM_BEGIN/DATA/END, waits for its OHAI greeting, sets flash geometry (SPI_SET_PARAMS), and
sends each segment through the browser's CompressionStream('deflate'). The baud switch uses the current baud as the
old-baud argument when the stub is running. If the stub fails to start the flasher re-syncs and flashes raw; browsers
without CompressionStream also flash raw.

## Validation
- level 1 only: source exists, JS syntax checked. Not run in a browser, not tested on hardware.
