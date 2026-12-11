# V63ev — Show plane limited to the bit depth; stream-safety fixes after a reported crash
**Timestamp:** 2026-12-11 18:25 WITA (UTC+08:00)
The owner reported: Show plane offers masks beyond the current bit depth, and a crash while navigating the tuning rows around Write order → Reset (the Release at area).
- **Show plane** now follows the bit depth (`showMaskFor`): 1..2^bits−1 (at 2 bits: 1..3), shown only with the planes that exist ("3 (0,1)"). Changing Bit depth drops planes beyond the new depth; if none is left, all are shown. Sending (I2C and SPI) uses the same filtered mask.
- **Crash: not reproduced on the host**. An AddressSanitizer + UBSan build of the tuning-demo test now sweeps every row in every Mux sync mode with both write orders, stepping each value up and down and rendering: no fault. That covers the I2C transport only; the SPI path runs only on the ESP8266. The following could crash the SPI path and are fixed:
  - `demoApply` ignored a failed `buildStreams()`, so a half-built stream (for example a page list with missing headers) could go to the SPI interrupt. Now the previous settings are kept and the error is logged.
  - The page loop now skips a missing (zero-length) page header or tail instead of reading past it.
  - Page-header buffer 96 → 128 B. The worst case is 95 B at 16 MHz, so this one did not overflow, but there is margin now.
  - If it still crashes, the serial output (the exception number and the `epc1` / stack lines) plus the transport and Mux sync mode would pin it down.
- Tests:
  - `oled2_stream_test`: the Show plane range at 2 bits, the wrap 1..3, and Bit depth changes trimming the mask (12 → 4 at 3 bits → all at 2 bits). Every SPI stream piece fits its buffer at all 8 clocks (page headers, command-only and data heads, unpark, start line, low mux, tail, setup). A page list with a missing header finishes without reading past it.
  - `oled2_menu_test`: the full row/value sweep (also run under ASan/UBSan, clean).
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
