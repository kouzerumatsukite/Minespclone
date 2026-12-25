---
title: nonos8266 build script writes one eboot + app image
summary: build-nonos.sh now makes build/minespclone_nonos.bin with elf2bin.py and eboot, like CI. Before, esptool elf2image wrote a 0x00000 file and an IROM file at 0x01010 that overlapped, and printed a 0x10000 file name that did not exist. AGENTS.md's espemu command now has the module's TFT offset and rotation, and its menu script reaches gameplay again. Checked by building and booting in espemu.
---
The last step of `platforms/nonos8266/build-nonos.sh` ran `esptool.py elf2image`. The nonos8266 linker script
(`eagle.flash.4m2m.ld`) puts `.irom0.text` at flash `0x1010`, right behind eboot, so esptool wrote
`minespclone_nonos-0x00000.bin` (about 40 KB of RAM segments) and `minespclone_nonos-0x01010.bin`, which overlap
in flash. The printed flash command named `minespclone_nonos-0x10000.bin`, a file that was never written.

The script now does what `.github/workflows/static.yml` already does: `elf2bin.py` from the ESP8266 Arduino core
joins `eboot.elf` and the app into `build/minespclone_nonos.bin`, flashed at `0x0`, with the image header's flash
clock set from `FLASH_MHZ` (default 80). The core folder is found two levels above `NONOS_SDK_DIR`; set
`ESP8266_CORE_DIR` to point elsewhere. If `elf2bin.py` or `eboot.elf` is missing, the script says so and stops
after the ELF. The Windows script `build-nonos.bat` makes no image and is unchanged. CI is unchanged.

AGENTS.md, espemu section: the ST7735 command now passes `--tft-offset 2,31 --st7735-rot 2`, which match the real
module (glass at frame memory 2,31, mounted upside down). Without them espemu showed every build upside down and a few
pixels off, while the owner's board shows them upright (espemu PR 87 sets the same in its web GUI presets). The menu
script gets a sixth down press, because the New World page has eight rows since World Height was added; with five it
landed on World Height and Enter changed it.

## Validation
- firmware compile: nonos8266, 160 MHz, flash 80 MHz, ESP8266 Arduino core 3.1.2 cloned from GitHub (IRAM 31,640 / 32,768 B), with the toolchain given by full path and by name on `PATH`
- emulator (espemu main 73975eb, ST7735 128x128): `build/minespclone_nonos.bin` boots, reaches the menu and a new world at about 5.5 fps, no exceptions or resets
- emulator: with the new flags the V64ex menu is upright and in place on Arduino, nosdk8266 and nonos8266, and the
  updated script reaches gameplay on all three (TFT) and on the OLED-only wiring
- hardware: not run
