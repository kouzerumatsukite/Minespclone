# V63gx — Grey OLED: Mux high per plane

**Timestamp:** 2026-12-14 08:10 WITA (UTC+08:00)

The owner ran V63gs with Mux high 48 and Mux low 16 on the panel: it looks good. Next ask: one plane drawn full
screen, the others on the game rows only:

- plane 0: 64 rows (grey + HUD)
- planes 1..3: 48 rows (grey only)

## Rows
- **Mux high 0 .. Mux high 3** replace the single Mux high row, one per plane, shown only for the planes of the bit
  depth (like the Plane brightness rows). Each is 16..64 rows, 1 per press, auto-repeat, wraps; default 64.
- **Mux low** is 1..64 again (V63gs capped it at Mux high, which has no single value now).
- **Divider** shows the range when the planes differ: `1/1 ~105-140Hz` (tallest plane first).

## Commands
- Plane k uses its own `A8 (Hk - 1)`, offset `D + Hk` and (Beam Up) start line `S + 64 - Hk`, as V63gs did for the
  one Mux high: every lit COM shows its full-scan RAM row whatever the plane's height. Plane 0 at 64 rows with the
  owner's setup (offset 16, start 48): `A8 3F D3 10 70`; planes at 48 rows: `A8 2F D3 00 40`.
- When the planes' Mux high differ, each plane sends its mux, offset and start line, also with Mux sync Off and
  Rewrite (before: only after a low-mux phase changed the mapping).
- Session setup: plane 0's mapping (and `A8` only when plane 0 is below 64 rows).
- Beam Up park: still `A8 (L - 1) D3 D 40|S` in the park transaction whenever any plane in use is below 64 rows.
  Beam Down: the V63eq delayed start line, with `D3 D` when any plane is below 64 rows.

## Timing
- Start-line wait, Park+write gap and show time use the tallest plane's frame (the slowest one), so every plane's
  frame is covered. Plane time is unchanged.

## Settings
- `mux_high[4]` replaces `mux_high, spare`: Settings 30 -> 32 B (3 copies: +6 B DRAM). `/oled2.cfg` version 12.
  A version 11 file gives every plane its one Mux high; version 9..10 files load with 64 rows everywhere.
- SPI stream buffer unchanged (1,925 B): a plane's head and unpark were already sized for 7 commands.

## Validation
- `bash tests/ui/run.sh`: see the PR for the result. New checks: per-plane rows (labels, visibility by bit depth,
  wrap), clamp, the 64/48/48/48 mix (per-plane commands with Park and Mux sync Off, setup, Divider text, waits),
  the row model with a 64-row plane 0 next to plane 1 at every Mux high (43,940 cases), the v11 file load.
- Not compiled for the ESP8266, not run on the panel.
