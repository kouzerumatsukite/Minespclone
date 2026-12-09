# V63ce — menu redraw loop

**Timestamp:** 2026-12-09 23:56 WITA (UTC+08:00)

Loop (Debug Trace on): render → `[TRACE] Stage: MENU_RENDER` → console line → `menu_console_dirty` → render → …

| Where | Before | Now |
|---|---|---|
| Wi-Fi pages (TFT) | full repaint on menu/status/console dirty | repaint on `menu_dirty` only |
| MENU_RENDER trace | logged for any pending render | logged only when `menu_dirty` |
| OLED menu | full redraw for every log line | only while the live log is shown |
