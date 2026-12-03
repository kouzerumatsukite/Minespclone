# V61p.3 — Active font position-table alignment experiment

The ELF/map analysis for the V61p.2 crash located the failing access in `font_draw()` at the first `pgm_read_word()` lookup into `font_current.pos`. The active `font_kouzuNx7_pos` table was linked at an address ending in `0x2`, so this release adds an explicit 4-byte alignment requirement to that table.

This is deliberately a one-variable experiment:

- `font_kouzuNx7_pos` receives `__attribute__((aligned(4)))`.
- The four `pgm_read_word()` position-table reads are unchanged.
- The V61p.2 TFT `writePixel()` transaction change is retained unchanged.
- The native font-adapter test asserts that the active table address is divisible by four.

The four native UI regression tests pass; the font-adapter test verifies the compiler's object alignment in the host test build. It does not prove the ESP8266 linker placed the IROM object at the expected address. After building the firmware, inspect the matching `.map`/`.elf` and confirm `font_kouzuNx7_pos` is 4-byte aligned, then test the TFT menu on hardware. If the exception remains, the next experiment should change the flash-read method rather than combine that change with this alignment test.

ESP8266 target compilation and physical hardware validation are pending.
