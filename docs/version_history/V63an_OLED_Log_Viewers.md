# V63an — OLED log viewers
**2026-12-08 15:08 WITA**

- Removed the "requires TFT display" guards for Show Session Log and saved sessions on OLED builds.
- `menuLogViewRows()`, `menuLogOpenSaved()`, `menuLogFetchSavedWindow()` in `device_ui.h`; `renderOledSpecialScreen()` gets a saved-file branch.
- OLED golden: new `OLED log viewers` section (8042 B). TFT golden unchanged.
- Needs: firmware compile; hardware check of a long log (each scroll re-reads the file).
