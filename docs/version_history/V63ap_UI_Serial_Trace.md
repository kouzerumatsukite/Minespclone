# V63ap — serial [UI] trace
**2026-12-08 17:12 WITA**

- `uiTrace()` (device_ui.h), called from `appLoop()`: boot line, page, live/saved log, Wi-Fi sub-pages, gameplay start/stop with the screen name.
- Setting handler wrapper: `setting <label>: old -> new` and `action <label>`.
- `UI_MENU_KIND` / `UI_GAME_SCREEN` name the menu build and the gameplay screen.
