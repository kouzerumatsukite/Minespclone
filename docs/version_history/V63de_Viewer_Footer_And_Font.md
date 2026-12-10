# V63de — Log viewers and About: no footer on the TFT, Nx7 text on the OLED

**Timestamp:** 2026-12-10 15:35 WITA (UTC+08:00)
**Track:** V (firmware UI)

## Request

Owner: the HUD should be hidden in About and the log viewer; the OLED viewer used a different font from the TFT, which felt off.

## Change

| File | What |
|---|---|
| `device_ui.h` | `menuLogViewRows()` on the TFT: (SCREEN_H − 18) / 8 = 13 (was 11, with the 16 px footer) |
| `device_ui_tft.h` | live log and saved-log/About views clear to the bottom edge and skip `menuRenderConsole(true, ...)`; while a viewer is open a status-only change is dropped, only new console text redraws the live log (before, the footer was repainted over the screen) |
| `device_oled_screens.h` | `renderLogWindow()` rows: `drawTextClipped` (Nx7) instead of `drawTextClippedSmall` (Nx6), clip 123 px |
| `tests/ui/golden/menu_snapshot_oled.txt` | the three "OLED log viewers" frame hashes; rows, scroll limits and alerts unchanged |

The menu pages keep their footer; only the full-screen viewers lose it.

## Validation

| Level | Result |
|---|---|
| 1 source | ✅ |
| 2 host tests | ✅ `sh tests/ui/run.sh` passes (TFT golden unchanged, OLED golden: 3 hashes); About and log captures checked on both displays |
| 3 native / 4 WASM | n/a |
| 5 firmware compile | ⬜ not run |
| 6–7 hardware | ⬜ not run: check that the TFT live log no longer flickers on Wi-Fi/heap changes, and how long session-log rows look in Nx7 on the OLED |
