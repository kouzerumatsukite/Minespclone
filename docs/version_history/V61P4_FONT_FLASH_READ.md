# V61p.4 — Byte-wise flash font-offset reads

The V61p.3 alignment-only experiment did not resolve the ESP8266 TFT menu crash. The new exception remained at `font_draw()`'s position-table lookup (`epc1=0x401001c6`, Exception 3), while `excvaddr` moved by two bytes. This release changes the access width without changing the renderer's menu flow or TFT transaction behavior.

## Change

Add `fontReadWord()`, forced inline so its instructions remain in the IRAM callers. It reads the low and high bytes separately with `pgm_read_byte()` and assembles the little-endian 16-bit glyph offset. Replace all four `pgm_read_word()` accesses to `font_current.pos` in `font_draw()` and `font_width()`.

The active `font_kouzuNx7_pos` table retains V61p.3's explicit 4-byte alignment. That alignment is not claimed as the fix; the controlled V61p.3 hardware test showed the crash persisted.

## Validation

The native font-adapter test checks representative position-table entries (including indices 45 and 46) through the byte-wise helper and retains the existing width, clipping, pixel, and transaction assertions. The other native UI tests are also run.

Native tests cannot prove ESP8266 IROM behavior. Build and flash this release, then verify TFT menu text rendering. If it still faults, provide the exact new `.elf` and `.map` from this build for instruction-level analysis. ESP8266 target compilation and hardware runtime validation are pending until performed by the user.
