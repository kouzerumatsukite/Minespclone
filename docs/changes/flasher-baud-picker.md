---
title: Web flasher baud rate picker
summary: web/flasher.html gets a Flash baud selector (115200-1500000, default 460800) using the ROM CHANGE_BAUDRATE command, with fallback to 115200; monitor stays at 115200. Not tested on hardware.
---
The flasher now switches the serial link to the chosen speed after sync (ROM command 0x0F, port closed and reopened
because Web Serial cannot retune an open port), flashes, then returns to 115200 for the serial monitor. If the switch
fails it falls back to 115200 and re-syncs. Each flash starts by reopening at 115200 so the ROM sync always works.

## Validation
- level 1 only: source exists. Not run in a browser, not tested on hardware.
