# V61n — Compile-time flash texture atlases

**Timestamp:** 2026-12-03 20:27:53 WITA (UTC+08:00)

## Change

The side and top 16×16 texture atlases are now generated as C++11 `constexpr` tables at compile time. The old mutable arrays occupied `BLOCK_COUNT × 256 × 2` bytes of BSS (7,168 bytes with the current 14 block IDs). Both immutable tables now carry `ENGINE_FLASH`, placing them in program flash on the ESP targets rather than the runtime DRAM working set.

The generator uses the same `hash2d` formula as before; `hash2d` is now a C++11-compatible `constexpr` function. The wood top-face ring uses a constexpr integer square root that produces the same floor result as the previous `sqrtf` calculation for all 16×16 pixels.

ESP firmware reads atlas bytes through `platformReadByte()` (`pgm_read_byte` on the Arduino targets). Native and WASM adapters use ordinary pointer reads. The renderer and diagnostic texture paths use this accessor, so the flash-resident tables are not accidentally dereferenced as ordinary RAM arrays on the ESP.

`initTexturesAndPalette()` now initializes only the mutable shaded RGB565 palette lookup table; it no longer builds either texture atlas at startup.

## Compatibility and expected memory effect

A native regression test reconstructs the previous runtime atlas algorithm and compares every side and top pixel against the constexpr tables. All 7,168 atlas bytes match exactly. The renderer's existing native frame checksums and WASM render smoke test also pass.

The source-level expected DRAM reduction is **7,168 bytes** (3,584 bytes per atlas), with the same amount added to program-flash data. Applied to the supplied linker report as a projection, static RAM would move from 53,812 to about **46,644 bytes (58.2%)**, and BSS from 43,016 to about **35,848 bytes**. These are estimates, not measured target results: the actual ESP8266 linker-section delta remains to be confirmed by a board build and its memory report; the Arduino/XTensa toolchain was not available in the patch environment.

No block IDs, palette indices, texture dimensions, world data, save formats, or rendering rules were changed.
