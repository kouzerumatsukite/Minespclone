# V63ey — Fix: Exception (9) on the tuning HUD's "Release at" row (unaligned literal copy)
**Timestamp:** 2026-12-11 19:24 WITA (UTC+08:00)
Hardware: the owner's crash capture (V63ew, I2C 4-bit, Park) with the matching ELF.
- **Decoded:** `Exception (9)` LoadStoreAlignment, `epc1=0x40235fbd`, which is `oled2::demoDrawInto` → `rowText` at oled_2bit_core.h:625 in V63ew, `snprintf(value, vn, "start")` for **Release at** in Park mode. `excvaddr=0x3ffe9a51` is that "start": the linker had merged it into the tail of "…world start" (`.rodata` at 0x3ffe9a51, an odd address), while GCC expanded the format-less `snprintf` into an inline copy with 16/32-bit loads. The live stack held the "Release at" label. Entering that row in Park ("start" is Park's default) crashed every time.
- **Fix:** new `text_copy.h` with `textCopy` / `textAppend`: noinline copies that read the source one byte at a time.
  - All literal copies that GCC could expand go through them: the 7 format-less `snprintf`s in the tuning HUD, `strcpy` ×2 (device_diagnostics.h), `strncpy` "Disabled" (server.h), `memcpy` ".r55" (region.h, itself a merged tail of "_dirty.r55"), `strcat` "." (device_oled_screens.h).
- **Guard:** `tests/ui/run.sh` now fails on any `snprintf` without format arguments, or `strcpy` / `strcat` / `strncpy` / `memcpy` with a non-empty string literal, in the firmware (as it already does for `pgm_read_word`).
- Validation: source + host tests (`tests/ui/run.sh` rc=0, guard passing). The root cause is confirmed from the ELF on hardware; the fix itself is not yet compiled for the ESP or run on hardware.
