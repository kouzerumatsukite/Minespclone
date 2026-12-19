# V64t — Web flasher compressed transfer

**Timestamp:** 2026-12-19 00:00 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The ESP8266 ROM has no compressed flashing, so the flasher uploads esptool's legacy stub (v1.11.1, GPL-2.0-or-later, see
web/STUB_LICENSE.md) with MEM_BEGIN/DATA/END, waits for its OHAI greeting, sets flash geometry (SPI_SET_PARAMS), and
sends each segment through the browser's CompressionStream('deflate'). The baud switch uses the current baud as the
old-baud argument when the stub is running. If the stub fails to start the flasher re-syncs and flashes raw; browsers
without CompressionStream also flash raw.

## Validation
- level 1 only: source exists, JS syntax checked. Not run in a browser, not tested on hardware.
