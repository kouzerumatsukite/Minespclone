# V63ep — No HUD ghost in the parked rows with the top-down beam
**Timestamp:** 2026-12-11 15:56 WITA (UTC+08:00)
The owner's photo (Mux low 16, Beam Down (C8)) shows the yellow HUD a second time, upright, in the bottom 16 rows. That is exactly the datasheet's remapped-scan behaviour (Table 10-2): with C8h and MUX N, COM k shows RAM row N−1−k. Because the planes are mirrored for C8h, those RAM rows hold the top of the picture, and COM0..N−1 are the physical bottom rows. So during every low-mux phase (pulse or park) the bottom N rows showed the HUD instead of their own content. With the library's C0h scan the low-mux rows already match (COM k shows row k), which is why it never showed before V63en.
- With Beam Down, the low-mux transaction now also sets display start line 64 − N (`lowMuxCommands`): `A8 (N−1) 40|(64−N)`, e.g. `A8 0F 70` for Mux low 16 and `A8 01 7E` for 2. COM k then shows RAM row 63−k, the same row as at full mux, so the parked rows keep their own picture.
- The head that restores full mux also restores start line 0: `A8 3F 40` (SPI `buildHead(…, startLine0)`, I2C command list). An I2C restart without panel init sends `A8 3F 40 C0`; a full re-init restores both anyway.
- Beam Up (C0h) is unchanged (no start-line commands).
- Tests:
  - `oled2_stream_test` models the panel per the datasheet (C8h, MUX N, start line S: COM k shows RAM (N−1−k+S) mod 64). For every Mux low 2..16, every parked COM shows its full-mux row (63−k); the owner's 16 gives `70h`; C0h sends no start line. The head with the start-line reset decodes to `78 00 A8 3F 40 81 c 20 00 21 00 7F 22 00 07`.
  - `oled2_menu_test`: I2C Park with Beam Down sends `A8 3F 40 81 c`, the plane, `A8 01 7E` per plane.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
