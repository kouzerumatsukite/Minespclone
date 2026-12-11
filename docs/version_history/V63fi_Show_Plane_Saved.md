# V63fi — Show plane saved as a full byte and used in gameplay; V63fh's SRAM saving measured (−1,712 B)
**Timestamp:** 2026-12-11 22:47 WITA (UTC+08:00)
Owner's request: keep Show plane as a whole byte so going back to a deeper bit depth doesn't lose the choice, and bring it to gameplay to watch single bitplanes in game.
- **Show plane is now a setting** (`Settings::show_mask`, bit k = plane k shown, default 0xFF):
  - It is saved with "Apply settings? Yes" and used by gameplay grey mode on every transport.
  - The demo no longer resets it to "all" at start or exit.
- **Only the low bits apply:** a bit depth of N uses bits 0..N−1 (none of them set = all shown, as before). The Show plane row changes only those bits; the rest of the byte stays as it was.
  - Changing Bit depth no longer touches the mask. Example: planes 0,2,3 chosen at 4 bits → drop to 2 bits (shows 0,1) → back to 4 bits gives 0,2,3 again.
- `/oled2.cfg` version 9, 28 B (show_mask + a spare byte; the struct stays an even size). Version 7..8 files (26 B) load with every plane shown; older ones as before.
- **SRAM, measured:** the owner's V63fh build (ELF + map) against V63ff, with `tools/sram_report.py`:
  - static DRAM 46,284 → **44,572 B (−1,712 B)**;
  - .rodata −1,736 B: switch tables −552, lab texts −369/−139/−137/−124/−105, log colouring −143, SPI tables −145;
  - .bss +24, of which +12 is `transportName`'s buffer;
  - flash +6,120 B; IRAM unchanged.
- `tools/sram_report.py --base` compares all switch tables (CSWTCH) as one item, since GCC renumbers them in every build.
- Tests: mask byte default, row on low bits only, bit-depth round trip keeps the planes, clamp, file v7 → v9 and v9 round trip; I2C hidden-plane path reads the session's mask.
- Validation: source + host tests (`tests/ui/run.sh` rc=0); not compiled for the ESP here.
