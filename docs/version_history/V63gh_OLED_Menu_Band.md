# V63gh — OLED Memory view menu stays out of the yellow band
**Timestamp:** 2026-12-12 16:18 WITA (UTC+08:00)
Owner's report (V63gg preview): the OLED Select menu box reached into the yellow band (rows 0..15).
- The OLED menu shows 4 rows at a time (box 43 px, rows 19..63, top border at row 19); the rest scroll with the cursor as before. It was 5 rows (53 px, from row 10). The TFT keeps 7.
- Test: the box's top border is below row 16; the window follows the cursor with 4 rows. Preview: `oled_menu_V63gh.png`.
- Validation: source; host tests `tests/ui/run.sh` rc=0; firmware compile and hardware run: not done.
