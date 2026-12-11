# V63el — Clean SSD1306 state on every init and every grey session
**Timestamp:** 2026-12-11 15:14 WITA (UTC+08:00)
The owner asked whether a "fading opcode" was sent by accident, supplied the SSD1306 datasheet Rev 1.5, and asked to protect against any quirk and always restart clean. The firmware never sends `23h` (Set Fade Out and Blinking, added in Rev 1.2 along with `D6h` Zoom In). But the module has no reset pin, so any mode a stray byte switched on (the most likely source: garbage on the bus with the swapped dual-SPI lines before V63eg) stays until power-off. The library's init does not cover the Rev 1.2+ commands.
- New `ssd1306_clean.h`: one PROGMEM command list, 22 B. In order:
  - `2E` (scroll off; RAM access is prohibited while scrolling);
  - `23 00` (fade/blink off), `D6 00` (zoom off);
  - `A8 3F`, `D3 00`, `40` (64 MUX, no offset, start line 0);
  - `A3 00 40` (full vertical-scroll area);
  - `A4` (display follows RAM), `A6` (normal, not inverse);
  - `D5 80`, `D9 F1`, `DB 40` (timing/drive = the grey-mode defaults);
  - `AF` (display ON).
  - Remap, COM scan, COM pins and the charge pump stay as the library's init sets them.
- **Every panel init** (`platformBeginSsd1306Menu`: boot, the return to 1-bit after a grey session, after the SPI Probe) sends the list right after `oled.init()`, then re-applies the library's own contrast (`setBrightness(getBrightness())`), because grey planes leave `81h` at the last plane's value.
- **Every grey session** sends it before its own D5/D9/DB, in the same command transaction (`sessionCommands`): over I2C on the I2C transport, inside the setup stream on SPI / SPI Async. The SPI setup buffer grew from 96 to 256 B (28 commands encode to well under 256 phase bytes).
- Tests:
  - `oled2_stream_test`: the session command list starts with the clean list and ends with the session's timing, and the list's timing equals the defaults. It encodes into one transaction (both line orders) that decodes to exactly `78 00` + the 28 commands with no I2C violations, within 256 B.
  - `oled2_menu_test`: an I2C session start sends the clean list; `platformBeginSsd1306Menu` sends it first and restores the library contrast.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware. A power cycle clears any mode set before this version; from now on, every init clears it too.
