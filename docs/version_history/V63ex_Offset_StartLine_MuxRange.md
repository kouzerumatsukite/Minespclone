# V63ex — Display offset (D3h) and Start line (40h–7Fh) rows; Mux low unlocked to 1..64
**Timestamp:** 2026-12-11 19:17 WITA (UTC+08:00)
The owner asked for Set Display Offset and Set Display Start Line in the tuning demo, and for the whole low-mux range.
- New HUD rows after Beam:
  - **Disp offset**: 0..63, shown as "12 (D3 0C)".
  - **Start line**: 0..63, shown as "12 (4C)".
  - Both auto-repeat and are sent with the session setup (`setupCommands` now: D5, D9, DB, C0/C8, `D3 o`, `40|s`; 10 commands). Changing either re-sends the setup and rebuilds the streams.
- The C8h low-mux start line is now relative to the base start line: `40 | (base + 64 − N)`. Every head, unpark and I2C restore goes back to `40 | base` instead of 40h. The panel model check (each parked row shows its full-mux row) holds for every base and every N.
- **Mux low** is unlocked: **1..64 rows** (`A8 00`..`A8 3F`; the datasheet calls 0..14 invalid, the owner had found 1 row does not work). It wraps 1 ↔ 64; at 64 the "low" mux is the full mux.
- Back to 1-bit without a re-init now also sends `D3 00` (with `A8 3F 40 C0`); a full re-init restores everything anyway (the clean list has `D3 00` and `40`).
- `Settings` +2 bytes (26 B): `disp_offset`, `start_line`. /oled2.cfg version 7; version 6 (24 B) and version 2..5 (22 B) files load with the new fields at 0.
- Tests:
  - `oled2_stream_test`: row texts, wraps, repeat, setup bytes, the relative low-mux start line over a grid of bases and N (1..64), Mux low wrap 1↔64 and the "64 rows A8 3F" text, clamping. The session, setup and head-builder expectations are updated for the 10-command setup and the start-line byte argument.
  - `oled2_menu_test`: version 7 header; the ASan sweep covers the new rows.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
