# V64fe — Optional 80 MHz flash build for the Arduino ESP8266 firmware

**Timestamp:** 2026-12-25 13:46 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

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
