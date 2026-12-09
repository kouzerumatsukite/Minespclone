# V63cd — pgm_read_word crashes

**Timestamp:** 2026-12-09 23:50 WITA (UTC+08:00)

## Capture (V63cc, TFT)
Wi-Fi keyboard opened → TFT stopped mid-way through the backspace icon → `Exception (9)`, `epc1=0x4021b0a2`, `excvaddr=0x402880ba`, `rst cause:2`, stage `STACK_PROBE_MENU_RENDER`. Stack words 0xF7DF (WHITE) and 0x6E (110, icon x) put it in `kb::drawIcon`.

## Cause
`pgm_read_word` on PROGMEM `uint16_t` tables. Already seen in V63aq (Exception 3 on the first menu table read). Places fixed: `kb::drawIcon` (V63bx), `splashBit` (V63bq, OLED splash → boot loop with an OLED).

## Rule
16-bit flash values: two `pgm_read_byte` reads (`kb::readU16`, `menuDatabaseReadU16`). `tests/ui/run.sh` refuses `pgm_read_word(` in firmware code.
