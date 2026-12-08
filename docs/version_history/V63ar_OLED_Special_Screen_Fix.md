# V63ar — OLED special screen fix
**2026-12-08 18:13 WITA**

- `renderOledSpecialScreen()` no longer returns early on clear dirty flags (the caller clears `menu_dirty` first).
- Harness: new section drives `renderMenuScreen()` (the real flow) for the Wi-Fi scan page and the live log.
- Lesson: host tests that call an inner render function directly can hide flag-ordering bugs; test through the outermost entry point.
