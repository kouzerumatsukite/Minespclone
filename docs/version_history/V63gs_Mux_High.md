# V63gs — Grey OLED: Mux high row (planes on fewer than 64 rows)
**Timestamp:** 2026-12-12 23:26 WITA (UTC+08:00)
Owner's request: run the grey (multi-plane) OLED on 48 scanned rows instead of 64 for a higher plane rate, and a
tuning row for the "mux high" (the full mux was fixed at A8 3F).

## The row
- OLED Special Mode tuning demo: **Mux high**, after Mux sync, shown in every mux mode. Value "48 rows A8 2F".
- Range **16..64** (16 is the SSD1306's smallest valid mux ratio), 1 row per press, auto-repeat while held,
  64 wraps to 16. Default **64**, so nothing changes until it is lowered.
- Mux low stays 1..64 for experiments but is kept at or below Mux high: lowering Mux high pulls Mux low down with
  it, and Mux low wraps at Mux high.
- Saved in /oled2.cfg version 11 (Settings 30 B: mux_high + a spare byte). Version 9 and 10 files (28 B) load with
  Mux high 64; older files as before.

## Which rows a plane lights
The full 64-row scan (Disp offset D, Start line S) stays the reference: every COM keeps showing the RAM row it shows
there. Mux low parks on the first Mux low COMs of the scan window; with the owner's setup (Beam Up, offset 16,
start 48, Mux low 16) those are the 16 HUD rows. At Mux high H < 64 a plane is shown with:
- offset **D + H** (= D - (64 - H)),
- start line **S + 64 - H** with Beam Up (C0h), **S** with Beam Down (C8h),
so it lights the other H rows, each with its own picture row. With Mux low = 64 - H the planes and the park light
every row once: at Mux high 48 / Mux low 16 the planes scan only the 48 game rows and the park only the HUD.

Row model (datasheet: D3 D moves COM D to COM 0; ROW r = RAM r + S): C0h COM c <- ROW (c + D) & 63; C8h COM c <-
ROW N-1-((c + D) & 63); lit while (c + D) & 63 < N. The host test checks it for both scans, offsets and start lines
every 5 / 7, Mux high every 4, Mux low every 5 (28,340 cases).

Without Park (Mux sync Off / Rewrite) the 64 - H skipped rows are dark; with the owner's start line 48 that is the HUD.

## Commands
- Session setup: D3 (D + H), 40 | plane start, then **A8 (H - 1)** after the clean list's A8 3F (only when H < 64).
- Plane head / unpark (Rewrite, Pulse, Park, Park+write): **A8 (H - 1)** where A8 3F was; after a low-mux phase
  also D3 (D + H) and the plane start line (before: only the start line, only with C8h).
- Low-mux phase, Beam Up (C0h) with H < 64: the park itself carries the park's mapping, **A8 (L - 1), D3 D, 40 | S**
  (up to 5 commands). With C0h a COM's RAM row does not depend on the mux ratio, and the plane mapping and the park
  mapping give every COM the same RAM row, so changing it with the park moves nothing on the glass; only which COMs
  are lit changes, and the new mux applies at the frame's end. No delayed transaction and no minimum Mux hold.
- Low-mux phase, Beam Down (C8h): as V63eq, one frame after the park (Mux hold permitting) the delayed transaction
  sends the park start line (S + 64 - Mux low), now with **D3 D** in front when H < 64; Mux hold shows "!" when
  too short for it (unchanged).
- Leaving the grey mode still sends A8 3F, start line 0, C0h, offset 0 for the 1-bit menus.

## Timing
- Refresh estimate (Divider row, start-line wait, Park+write show/gap times) counts Mux high rows: 48 rows ->
  ~140 Hz where 64 rows gave ~105 Hz with the owner's oscillator 15 / divider 1 / precharge 2+3 (4/3).
- Park+write shows a plane until the beam is past row Mux low + 2 of a **Mux high** frame (was of 64).
- Plane time is not changed: with 10 ms planes the rate stays 100 planes/s; lower Plane time (e.g. 7.5 ms) to use
  the faster frame.

## Memory
- SPI stream buffer 1,778 -> 1,925 B (heap, SPI sessions only): head and unpark slots 84 -> 98 B (7 commands),
  low-mux slot 63 -> 84 B (5 commands), delayed start-line slot 56 -> 70 B (3 commands), each sized for 80 MHz and
  checked at every SPI clock.
- Settings +2 B (3 copies: +6 B DRAM).

## Not done
- Pages that a plane does not light are still written (the writes are page-aligned only at H = 48 / 56 and only
  with some offsets); the HUD skip (V63fy) already keeps the HUD pages out of most planes.

## Validation
- Source.
- Host tests: `bash tests/ui/run.sh` (see the PR for the result).
  - `oled2_stream_test`: the row (range, wrap, Mux low following), clamp, setup (12 commands at 48 rows), refresh
    4/3, the plane / park command lists for the owner's setup, C8h at 64 rows unchanged, the row model above, every
    slot at every SPI clock.
  - `oled2_menu_test`: settings file version 11 (30 B), a version 9 file (28 B) loads; I2C Park and Park+write at
    48 rows send D3 10 70 / A8 2F D3 00 40 + contrast / A8 0F per plane; Mux sync Off sends only the contrast and
    the setup holds A8 2F; the SPI head, unpark and delayed transactions hold the same commands.
- Firmware compile: not done. Hardware: not run (the row maths is from the datasheet model; the owner's panel
  decides).
