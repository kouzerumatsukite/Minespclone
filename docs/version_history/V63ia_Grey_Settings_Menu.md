# V63ia — Grey Settings: the grey tuning rows as an ordinary menu page

**Timestamp:** 2026-12-17 15:21 WITA (UTC+08:00)

The owner asked for a way to change the grey OLED tuning without entering grayscale mode, from the ordinary menu UI,
with the list shared with the tuning demo's menu so nothing is duplicated. Built on V63hv (plane pages, PR 13). First written as V63gz, then V63hd, V63hw and V63hy; renumbered to V63ia after PR 13 (V63hv), PR 31 (V63hx) and PR 28 (V63hz) were merged.

## Menu
- **Others > Experimental > OLED Special Mode > Grey Settings** (new, between Tuning Demo and SPI Probe).
- The page lists the tuning demo's rows (`oled2::Row`) in the demo's order, with the demo's own labels and values
  (`oled2::rowText`), then **Apply settings** and **Back**. Rows appear and disappear exactly as in the demo: the
  per-plane rows follow Bit depth, Mux low / hold follow Mux sync, the SPI rows show `n/a` without the SPI pins.
  A row added to the demo shows up here with no menu change.
- **Left / Right** (and Select, as Right) change the working copy (`oled2::live`) through `oled2::rowAdjust`, the
  same function the demo uses; held keys repeat only on the rows the demo repeats (`oled2::rowRepeats`). Nothing is
  sent to the panel and no grey session starts: the normal menu keeps running.
- **Apply settings** copies the working copy to the applied settings and saves `/oled2.cfg` (value `Save` when
  something changed, `saved` otherwise). Gameplay and the Tuning Demo then start from it.
- **Back** (or leaving the page any other way) drops changes that were not applied (value `drops changes`) and logs
  `[OLED2] Grey Settings closed, changes dropped`.
- Each change logs `[UI] GREY SETTINGS menu | setting <row>: <old> -> <new>`.

## Plane pages (V63hv)
- The main list shows **Plane k rows** like the demo. Left/Right (or Select) on it opens **PLANE k ROWS**: that plane's
  Mux high, Offset and Start nudges, Plane time and Back, read from the same V63hv page rows as the demo (`rowVisible(r, s, k)`,
  `rowOpenTarget`). A plane's page has no Apply / Back items; its own Back row (or Left/Right on it) returns to
  Plane k rows on the main list. Up/Down wrap within the page. A held key never flips pages.
- Leaving Grey Settings, or opening it again, starts on the main list. Apply and Back on the main list cover the
  page changes too.

## Tuning demo keys (owner's ask)
- In the tuning demo **Up/Down now pick the row** (Down = next) and **Left/Right change its value** (Right = +1),
  the same keys as on the Grey Settings page. Before (V63eu) Left/Right picked the row and Up/Down changed the value.
- The HUD's `<` `>` now bracket the value (`label   <value>`); the up/down hint under the value now stands for the row.
- Held keys: a held Left/Right repeats the value on the rows that repeat (plane brightness speeds up as before); a
  held Up/Down repeats the row move. The Apply dialog keeps Left/Right for Yes / No / Cancel.

## Long pages
The OLED and TFT renderers hold 8 rows. Grey Settings has up to ~30, so `menuBuildItems` now builds a window of 8
rows around the cursor (`menu_window_base`, cursor − 3 clamped to the page). Both renderers index their items from
that base; the OLED page counter still shows the full count (`9/29`). Pages of 8 rows or fewer have base 0, so every
other page draws as before.

## Code
- `menu_database.h`: `MENU_PAGE_OLED2_SETTINGS`, items `MENU_ITEM_OLED2_SETTINGS`, `_SET_ROW`, `_SET_APPLY`,
  `_SET_BACK`. `device_session.h`: `STATE_MENU_OLED2_SETTINGS` (21).
- `device_oled_2bit.h`: `oled2::menu_page`, `menuRowCount`, `menuRowAt`, `menuIndexOfRow` (visible rows of that page in
  `rowStep` order), `liveChanged`.
- `device_ui.h`: dynamic page (like Log files), the window, `menuO2SettingRow`, Apply / Back.
- `device_ui_tft.h`, `device_ui_oled.h`: items read from `menu_window_base`.

## Cost
- DRAM: +5 B (`menu_window_base`, `oled2::menu_page`); the names and descriptions are in flash. No IRAM code added. Not built for the
  ESP8266 yet, so these are counted from the source, not measured.

## Tests
- New `tests/ui/oled2_settings_menu_test.cpp` (ASan / UBSan, in `tests/ui/run.sh`): same rows and texts as the demo,
  window and both renderers at every cursor, wrap, Left/Right change `live` only with no panel commands, log line,
  held repeat, bit depth 2→1→3 hides and shows the plane rows, Mux sync Off hides Mux low / hold, plane pages open / adjust / wrap / Back, Apply saves and
  reads back, Back drops changes, the Tuning Demo starts from the applied values, short pages keep base 0.
- `oled2_menu_test`: OLED Special Mode has 5 rows; demo key helpers and the held-key test use the new keys.
- Host only: not compiled for the ESP8266, not run on the board.
