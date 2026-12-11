# V63fs — TFT footer: URL line in yellow
**Timestamp:** 2026-12-12 06:55 WITA (UTC+08:00)
Owner's request: make the link (http://minespclone.local) yellow in the TFT footer.
- `device_ui_tft.h`: on page 2 the URL line is `TFT_YELLOW`; the STA/AP lines keep their colours.
- Validation: source; host tests `tests/ui/run.sh` rc=0; host preview frames (`tft_footer_preview_V63fs.png`); firmware compile and hardware run: not done.
