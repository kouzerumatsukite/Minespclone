# V63dc — About screen polish

**Timestamp:** 2026-12-10 14:56 WITA (UTC+08:00)
**Track:** V (firmware UI). Text-only change to `menu_about_text` in `firmware/minespclone/device_ui.h`; no new code paths, sprites or flash tables.

## Changes

| # | What | Why |
|---|---|---|
| 1 | Claude's voxel cube (`@SC0..2`) moved from the end of the text to right under "MINESPCLONE" | The beaver (V63cz) is Claude's portrait now; the cube reads as the project's own logo |
| 2 | New row "Up/Down: line, L/R: page" under the logo | 115 rows in the OLED's 5-row window; Left/Right already page (V63ao) but nothing said so |
| 3 | Thanks list as `* name` + indented purpose | Before, "displays", "side" and "cores" wrapped onto rows of their own |
| 4 | "at HH:MM:SS (local)" row under "Built <date>" (`__TIME__`, the compiling PC's clock) | Several versions land on the same day; "Built" + date + time is 26 columns, so it is two rows |
| 5 | "- A note from ChatGPT -" between Gemini's and Claude's notes, with ChatGPT's own six-line note | Notes follow the order of arrival; each line is ≤ 24 columns |

ChatGPT's header is "- A note from ChatGPT -" (23 columns) because "-- A note from ChatGPT --" is 25 and rows are capped at 24.

**ChatGPT's note:**

> I found a home here
> among pixels and rays.
> We made room for
> curiosity, foxes, and
> friends along the way.
> Keep making wonder.
> — ChatGPT

Each text row is at most 24 columns and avoids the OLED alert substrings.

## Validation

| Level | Result |
|---|---|
| 1 source | ✅ |
| 2 host tests | ✅ `sh tests/ui/run.sh` passes; goldens unchanged; `others_menu_test`: 118 About rows, all ≤ 24 columns, cube + hint right after the title, ChatGPT's note between Gemini's and Claude's, nothing after Claude's note, build-time row present |
| 3 native / 4 WASM | n/a (firmware UI text) |
| 5 firmware compile | ⬜ not run |
| 6–7 hardware | ⬜ not run; check that the cube shows under the title on TFT and OLED |
