# V63eo — Running version in the menu titles
**Timestamp:** 2026-12-11 15:42 WITA (UTC+08:00)
The owner wants to see which version is running without navigating anywhere or restarting the board.
- Main menu title: **"Minespclone  Vxxyy"** (two spaces; was "MINESPCLONE MENU").
- Others > About title: **"Minespclone Vxxyy"** (was "ABOUT"), on the OLED and in the TFT header.
- Both come from `MINESPCLONE_VERSION`, built into the flash string, so they follow every release automatically. The title buffer grew from 18 to 24 B (`menuTitleForState`), and so did the OLED About/saved-log title (16 → 24 B). The log-window title band allows 20 characters (was 12; "LOG #000002" still fits).
- Fit on the 128 px OLED: the main title is 98 px with the "1/7" counter at the right; the About title is 95 px, still clear of a "-120" scroll offset (rendered and checked).
- Tests: `others_menu_test` expects the new About title. Both UI goldens were regenerated; the only changes are the main-menu title (`Minespclone  VTEST` with the harness version) and the main page's framebuffer hashes.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
