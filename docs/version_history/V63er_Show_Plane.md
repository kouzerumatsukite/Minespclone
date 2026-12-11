# V63er — Tuning demo: Show plane (isolate planes)
**Timestamp:** 2026-12-11 16:54 WITA (UTC+08:00)
The owner wants to isolate planes: a bitwise mask, 1..15, where 1 shows plane 1 only and the rest are blacked out.
- New HUD row **Show plane** (right after the plane brightness rows): 1..15, wraps, auto-repeats when held.
  - Bit k shows plane k. The HUD's plane rows count from 0, so 1 = Plane 0, 2 = Plane 1, 4 = Plane 2, 8 = Plane 3; the value reads e.g. "5 (0,2)".
  - Bits beyond the current bit depth do nothing.
- A hidden plane is still sent, with its usual timing, brightness and mux handling, but black below the HUD. The 16 HUD rows stay, so the settings line stays readable. The timing of the remaining planes is unchanged, so what you see is exactly that plane's share of the real picture.
  - I2C: the hidden plane's non-HUD pages are set aside in a 1 KB scratch buffer (allocated on first use in the session, freed with it), zeroed, sent, and put back.
  - SPI / SPI Async: `planeByte` returns 0 outside the HUD pages while streaming (no copy). It also handles the C8h mirror and both canvas layouts (HUD in buffer pages 0–1, or 6–7 when the canvas is stored rotated).
- The mask is a demo-only diagnostic: not part of Settings, never saved, 15 at every demo start and outside the demo (gameplay always shows all planes).
- Tests:
  - `oled2_stream_test`: row text ("15 (0,1,2,3)", "1 (0)", "5 (0,2)"), the wrap 15↔1, repeat. `planeByte` for both HUD layouts, mirrored or not, shown or hidden, against the reference. A 2-plane stream with plane 0 hidden decodes to its HUD pages only and plane 1 unchanged. Row order: Show plane follows the visible plane rows.
  - `oled2_menu_test`: I2C with plane 0 hidden sends it black outside the HUD; the drawing buffer is restored exactly; the mask is back to 15 after the demo.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
