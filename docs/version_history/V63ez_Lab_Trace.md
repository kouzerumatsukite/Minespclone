# V63ez — Serial trace of every move in the tuning demo ("lab")
**Timestamp:** 2026-12-11 19:32 WITA (UTC+08:00)
The owner asked for every navigation in the experiment menu to be tracked on the serial port.
- The tuning demo now logs:
  - the row the cursor starts on, and every row it moves to, with its value: `[OLED2] lab row: Plane 1 = 128`;
  - every value change, before → after, with "(held)" for auto-repeats: `[OLED2] lab Plane 1: 128 -> 127`;
  - the Apply dialog: when it opens (`[OLED2] lab: Apply settings? (Yes/No/Cancel)`), each highlighted choice (`[OLED2] lab dialog: Cancel`) and the one chosen (`[OLED2] lab dialog chosen: …`).
  - These come on top of the existing lines: menu pages (`[UI]`), session start/settings, `demo closed, …`, and planes/s every 2 s.
- The log goes through `platformLog`, so it also appears in the on-screen log and saved logs, and follows the Log Settings switches. A held key logs each repeat (about 11 lines/s).
- Tests: `oled2_menu_test` checks the row and value-change lines and the dialog lines in the captured serial output.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
