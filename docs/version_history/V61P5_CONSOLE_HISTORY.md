# V61p.5 follow-up — Scrollable console history

- Expand the diagnostic ring buffer from two rows to eight retained text rows while keeping the compact TFT footer at exactly two visible rows.
- Preserve word-aware wrapping, hard-wrap for overlong words, per-character ANSI colors, and chronological scroll-up behavior.
- When the selected menu item has no description, reuse the four-row description panel as a console-history viewer. The newest four retained lines appear by default, with the newest at the bottom.
- Use horizontal input (`A`/left = older, `D`/right = newer) to browse history pages without changing the selected menu item. The header shows the current history offset.
- Back entries intentionally have no description, making them convenient places to inspect history. Entries with descriptions retain their normal help text.
- STA/AP status remains pinned in the footer and does not scroll with console output. The OLED layout is unchanged.
- Native C++ tests cover eight-line rollover, the two-row live view, four-row history pages, older-page offsets, wrapping, and ANSI colors. ESP8266 target compilation and physical TFT/OLED validation remain pending.
