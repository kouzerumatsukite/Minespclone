# V63cx — About: CutieGPT's companion portrait

- **Timestamp:** 2026-12-10 07:35 WITA (UTC+08:00)
- **Changed:** `about_sprites.h` adds an original 24×24 CutieGPT mascot sprite (golden fox, glasses, green scarf, star halo, pink accents), stored as 4-bpp palette data in flash.
- **About text:** three `@SG0..2` marker rows appear beneath `ChatGPT / Companion :3`, between Gemini and Claude's existing credits.
- **Compatibility:** existing Kouzy (`@SK`) and Claude (`@SC`) portraits are unchanged; the shared sprite renderer handles all three.
- **Tests:** `others_menu_test` checks marker parsing, sprite coverage and OLED mask coverage.
- **Validation:** source ✅ · focused host test ✅ · full test runner blocked by an ASan runtime load-order error in this environment · firmware compile ⬜ · hardware ⬜.
