# V64bg — Align Pause and Zoom with the Render Lab viewport

**Timestamp:** 2026-12-21 15:33 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Pause game now lines up with the left edge of the rendered canvas, and the Zoom controls end at its right edge. On wide layouts they share the row with Show console and the inspector toggles. If those controls would collide, Pause and Zoom wrap to a separate viewport-aligned row. The default 4× zoom, saved zoom and splitter settings, and right-aligned inspector toggles are unchanged.

Checked in Chromium at desktop and phone widths, with the console open, after moving the splitter, at 80% UI scale, and in Fit and 1× modes.
