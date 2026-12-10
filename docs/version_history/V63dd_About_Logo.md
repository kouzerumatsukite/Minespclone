# V63dd — About: splash logo and big title

**Timestamp:** 2026-12-10 15:26 WITA (UTC+08:00)
**Track:** V (firmware UI)

## Request

Owner: make the About screen fancier. "MINESPCLONE" in the bigger `kouzuNx8` font, centred, with the cube from the splash above it.

## Change

| File | What |
|---|---|
| `device_ui.h` | About text starts with `@L0`..`@L3`, `@TMINESPCLONE`, a blank row, the page hint. `menuAboutLogoSlice()` / `menuAboutTitle()` parse the two new marker kinds (`MENU_ABOUT_LOGO_ROWS = 4`). `drawSplashScreen()` calls `tftGrassBlock(64, 6, 24, 26, ...)`. |
| `device_ui_tft.h` | `tftGrassBlock()`: the V63bq splash block as a function with a row clip; `menuAboutLogoTft()` (half 16, side 12: 32x32 with the shadow), `menuAboutTitleTft()` (Nx8, centred, white). The saved-log/About viewer draws them on marker rows. |
| `device_oled_screens.h` | `splashBlockScaled(c, ox, oy, scale, yMin, yMax)`; `splashBlock()` = scale 1 (same pixels as before). |
| `device_ui_oled.h` | OLED viewer: logo rows draw the 2x cube (30x28, 4 px from the top of row 0), the title row `drawTextBig` centred. |
| `tests/ui/others_menu_test.cpp` | header rows, marker parsers (incl. `@L4`, `@L10`, `@T` alone), no `@SC` left. |

The cube sprite data (`@SC`) stays in `about_sprites.h` but is no longer referenced by the text.

## Validation

| Level | Result |
|---|---|
| 1 source | ✅ |
| 2 host tests | ✅ `sh tests/ui/run.sh` passes, goldens unchanged; TFT splash framebuffer hash identical before/after (`c3a4ba9f` on the host mock); TFT and OLED About captures checked |
| 3 native / 4 WASM | n/a |
| 5 firmware compile | ⬜ not run |
| 6–7 hardware | ⬜ not run: check the 2x cube on the real two-colour OLED and the 32 px block on the ST7735 |
