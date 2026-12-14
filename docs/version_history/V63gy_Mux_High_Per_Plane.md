# V63gy — Grey OLED: Mux high per plane, plane pages with offset and start line nudges

**Timestamp:** 2026-12-14 08:50 WITA (UTC+08:00)

The owner ran V63gs with Mux high 48 and Mux low 16 on the panel: it looks good. Next ask: one plane drawn full
screen, the others on the game rows only:

- plane 0: 64 rows (grey + HUD)
- planes 1..3: 48 rows (grey only)

Then: "you need to also set scan line start and display offset for each plane ... yeah perplane submenu i need, bcz
mux is weird". The worked-out per-plane offset and start line keep every plane on its full-scan RAM rows; the nudges
let the owner move one plane off them on purpose.

## Rows
- **Plane 0 rows .. Plane 3 rows** replace the single Mux high row, one per plane, shown only for the planes of the
  bit depth (like the Plane brightness rows). The value is a summary of what the plane sends: rows, offset, start
  line, e.g. `64 D3 10 70` and `48 D3 00 40`.
- Each opens the plane's page (demo HUD: a value key on the row; Back: a value key on Back). Left/Right stay on the
  page:
  - **Pk Mux high**: 16..64 rows, 1 per press, auto-repeat, wraps; default 64. Shown `48 rows A8 2F`.
  - **Pk Offset**: a nudge added to the worked-out offset, -32..+31 (mod 64), auto-repeat. Shown `+1 (D3 01)`.
  - **Pk Start**: a nudge added to the worked-out start line, -32..+31 (mod 64). Shown `-1 (7F)`.
  - **Pk Back**: back to "Plane k rows".
- Page rows are `R_PAGE + 4k + item`; `rowVisible(r, s)` lists the main list, `rowVisible(r, s, k)` plane k's page,
  `rowStep` stays on the row's page and `rowOpenTarget` gives where Open / Back goes, so another menu can show the
  same pages.
- **Mux low** is 1..64 again (V63gs capped it at Mux high, which has no single value now).
- **Divider** shows the range when the planes differ: `1/1 ~105-140Hz` (tallest plane first).

## Commands
- Plane k uses its own `A8 (Hk - 1)`, offset `D + Hk + offset nudge` and (Beam Up) start line `S + 64 - Hk + start
  nudge`, as V63gs did for the one Mux high; with no nudge: every lit COM shows its full-scan RAM row whatever the plane's height. Plane 0 at 64 rows with the
  owner's setup (offset 16, start 48): `A8 3F D3 10 70`; planes at 48 rows: `A8 2F D3 00 40`.
- When the planes' Mux high or nudges differ, each plane sends its mux, offset and start line, also with Mux sync Off
  and Rewrite (before: only after a low-mux phase changed the mapping). `D3` goes whenever some plane's offset moved
  (Mux high below 64 or an offset nudge).
- Session setup: plane 0's mapping (and `A8` only when plane 0 is below 64 rows).
- Beam Up park: still `A8 (L - 1) D3 D 40|S` (the base mapping) in the park transaction whenever any plane in use is
  below 64 rows or has a nudge. Beam Down: the V63eq delayed start line, with `D3 D` when some plane's offset moved.

## Timing
- Start-line wait, Park+write gap and show time use the tallest plane's frame (the slowest one), so every plane's
  frame is covered. Plane time is unchanged.

## Settings
- `mux_high[4]` replaces `mux_high, spare`, then `offset_adj[4]`, `start_adj[4]`: Settings 30 -> 40 B (3 copies:
  +30 B DRAM). `/oled2.cfg` version 13. A version 12 file keeps its Mux highs with no nudges; a version 11 file gives
  every plane its one Mux high; version 9..10 files load with 64 rows everywhere.
- SPI stream buffer unchanged (1,925 B): a plane's head and unpark were already sized for 7 commands.

## Validation
- `bash tests/ui/run.sh`: see the PR for the result. New checks: per-plane rows (labels, visibility by bit depth,
  wrap), clamp, the 64/48/48/48 mix (per-plane commands with Park and Mux sync Off, setup, Divider text, waits),
  the row model with a 64-row plane 0 next to plane 1 at every Mux high (43,940 cases), the v11 and v12 file loads;
  plane pages (labels, summary, Open / Back, stepping that stays on the page, nudges and their commands with Park, Off
  and Beam Down, wrap and clamp) and the demo HUD opening a page, nudging plane 1 and going Back.
- Not compiled for the ESP8266, not run on the panel.
