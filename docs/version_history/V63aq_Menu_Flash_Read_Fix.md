# V63aq — menu flash-read fix
**2026-12-08 18:04 WITA**

- V63ak capture: Exception 3 at the first menu render, fault address = the Main page's item-id table.
- `menuDatabaseReadU16()`: two `pgm_read_byte()` reads instead of `pgm_read_word()`.
- Lesson recorded in AGENTS.md: read flash tables with `memcpy_P` / `pgm_read_byte` only; the host build cannot catch direct flash reads.
