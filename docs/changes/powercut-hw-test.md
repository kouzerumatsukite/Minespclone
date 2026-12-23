---
title: Real-board power-cut test image for R55 and R6E1
summary: Test-only nosdk8266 image that checks R55 and R6E1 against an independent raw-flash log of acknowledged edits while power is pulled; emulator chains of 500 cuts passed, planted lost edits caught, not yet run on a board.
---
Adds `tools/powercut_hw/` (firmware, build script, emulator chain runner, README, prebuilt images). The image is test only: it formats the board's LittleFS area and uses flash sectors 0x3F8000 and 0x3F9000. No engine, storage or format code changes.

## Validation
- source written, firmware compile (gcc-xtensa-lx106 13.2, nosdk8266): yes
- emulator (esp-emu-gui a5c78a2, byte-prefix power cuts): 2 x 250 cuts on V64du (default 4 KiB R55 checkpoints, 204 segment crossings), 0 failures; planted lost acknowledged edit in R55 and in R6E1 both caught
- emulator, V2 image on V64dv (20 MHz flash clock, boot check): 2 x 100 cuts, 0 failures; planted lost edits in R55 and in R6E1 both caught again
- hardware: the V64du image crashed at its first instruction from flash (exception 0 at `setup()`); the cause is not confirmed. V2 runs at the ROM flash clock and checks flash contents and reads at boot; V2 not run on a board yet
