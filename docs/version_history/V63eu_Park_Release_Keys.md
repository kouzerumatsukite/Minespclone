# V63eu — Release at in Park mode; tuning demo keys: Left/Right = row, Up/Down = value
**Timestamp:** 2026-12-11 17:57 WITA (UTC+08:00)
The owner wants **Release at** in Park mode (that is what it is for: race the beam without Park+write's waits) and the tuning demo's keys swapped to match the HUD's "<" ">" markers.
- **Release at** now shows in **Park** as well as Park+write.
  - In Park: **start** (the default, same as before: contrast + full mux right before the write) or **page 1..7**. With a page, the plane is written parked page by page, released (`81 c A8 3F [40]`) after that many pages, and parked again right after the write.
  - "end" exists only in Park+write: Park parks right after the write, so "end" would never show the plane. A saved "end" reads as "start" in Park (`releasePage`).
  - Park+write is unchanged: page 0..7 or end.
- **Keys in the tuning demo:** **Left/Right** choose the HUD row, **Up/Down** change its value (Up = +1). A held Up/Down auto-repeats on the same rows as before (plane brightness still speeds up). The Apply dialog still uses Left/Right for Yes/No/Cancel.
- I2C and SPI both follow the same release logic (`relStyle`: Park+write, or Park with page ≥ 1).
- Tests:
  - `oled2_stream_test`: Park release values (start, wrap to 7, page 1) and the "end" → start reading.
  - `oled2_menu_test`: all tuning-demo keys go through the new mapping (row/value helpers, held Up/Down for repeat and acceleration, held Down on Bit depth acts once). I2C Park with release 2 sends nothing before the first page, then the unpark after exactly 2 pages.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
