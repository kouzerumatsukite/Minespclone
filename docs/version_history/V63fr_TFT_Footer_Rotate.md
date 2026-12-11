# V63fr — TFT menu footer: rotating two-line status with heap
**Timestamp:** 2026-12-12 06:52 WITA (UTC+08:00)
Owner's request: fit the four OLED status lines (STA, AP, URL, clients + heap) on the TFT, as a rotating two-line footer.
- `device_ui.h`: `tftStatusPageTick` flips the footer page every 4 s; `menuStatusSync` marks the footer dirty on each flip.
- `device_ui_tft.h` (`menuRenderConsole`): page 0 = `STA READY: <ip>` / `STA OFFLINE` and `AP READY: <ip>` / `AP OFFLINE`; page 1 = `http://minespclone.local` and `Client: N  Heap free: NKB` (falls back to `Cli: N  Heap: NKB` when `menuFontWidth` says it is wider than 152 px). The old `WS:n FREE:nK` text is gone (replaced by page 1).
- STA is tested with `ws_ctrl.sta_connected`, as on the OLED.
- Validation: source; host tests `tests/ui/run.sh` rc=0; host preview frames rendered with the mock LCD (`/home/claude/out/tft_footer_preview_V63fr.png`); firmware compile and hardware run: not done.
