---
title: Optional 80 MHz flash build for the Arduino ESP8266 firmware
summary: New PlatformIO env esp8266_160mhz_flash80 (flash read at 80 MHz); defaults stay at 40 MHz. In espemu Plane AoS runs 4.9 -> 5.5 fps, Vertical Sweep 12.5 -> 13.9 fps, HDDA 4.7 -> 4.9 fps. Not flashed.
---
The Arduino build reads its flash at 40 MHz, so code that runs from flash (everything except the IRAM tier) pays
iCache refill stalls. `pio run -e esp8266_160mhz_flash80` builds the same firmware with the image header's flash
clock set to 80 MHz. With arduino-cli the same thing is
`--build-property build.flash_freq=80` on the d1_mini FQBN. The two images differ only in the header byte and the build time strings.

espemu, same scene and camera, `tools/espemu_renderer_bench.py --seg=8`:

| Renderer | 40 MHz flash | 80 MHz flash |
|---|---|---|
| HDDA | 4.74 fps | 4.94 fps |
| Vertical Sweep | 12.46 fps | 13.90 fps |
| Plane AoS | 4.90 fps | 5.50 fps |

## Validation
- firmware compile: arduino-cli, esp8266 core 3.1.2, `xtal=160,eesz=4M2M,vt=flash` with `build.flash_freq=80`; IRAM unchanged (32,627 B), header byte 0x4f (0x40 for 40 MHz).
- espemu only. Not run on hardware: some flash chips do not read reliably at 80 MHz, so flash it and check boot, Wi-Fi and a saved world first.
