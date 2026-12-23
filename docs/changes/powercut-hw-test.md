---
title: Real-board power-cut test image for R55 and R6E1
summary: Test-only nosdk8266 image that checks R55 and R6E1 against an independent raw-flash log of acknowledged edits while power is pulled; emulator chains passed, planted lost edits caught; first real-board boots all passed.
---
Adds `tools/powercut_hw/` (firmware, build script, emulator chain runner, README, prebuilt images). The image is test only: it formats the board's LittleFS area and uses flash sectors 0x3F8000 and 0x3F9000. No engine, storage or format code changes.

## Validation
- source written, firmware compile (gcc-xtensa-lx106 13.2, nosdk8266): yes
- emulator (esp-emu-gui a5c78a2, byte-prefix power cuts): 2 x 250 cuts on V64du (default 4 KiB R55 checkpoints, 204 segment crossings), 0 failures; planted lost acknowledged edit in R55 and in R6E1 both caught
- emulator, V2 image on V64dv (20 MHz flash clock, boot check): 2 x 100 cuts, 0 failures; planted lost edits in R55 and in R6E1 both caught again
- emulator, V3 image (tries 80 MHz with the IO_MUX bit, splits R55 read times, retries a refused R6E1 compaction): 3 x 50 cuts, 0 failures; both planted lost edits caught
- hardware (owner's ESP8266, V2 image, 2026-12-24 WITA): reset button, 8 boots, 8 passes; then boots 13-21 and 24-31, 17 passes, up to 17 real power cuts (some may be CoolTerm reconnect resets); no lost acknowledged edit. Boots 9-12, 22 and 23 are in no log. Program reads at the ROM clock and 40 MHz were correct, at 80 MHz (SPI0 CLOCK only, as nosdk8266 sets it) about 99.7 % of words were wrong, which fits the V64du image's crash at `setup()`. V3 image, boots 33-35: 3 passes (resets and cuts not separated), 80 MHz reads all correct once IO_MUX bit 8 is set (4 of 4 boots), R55 reads 13-18 ms from the dirty log and 43-83 ms from a snapshot
