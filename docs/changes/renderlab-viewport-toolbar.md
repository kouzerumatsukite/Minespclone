---
title: Align Pause and Zoom with the Render Lab viewport
summary: Pause game follows the canvas’s left edge and Zoom follows its right edge, even when changing zoom or resizing the split panels.
---
Pause game now lines up with the left edge of the rendered canvas, and the Zoom controls end at its right edge. On wide layouts they share the row with Show console and the inspector toggles. If those controls would collide, Pause and Zoom wrap to a separate viewport-aligned row. The default 4× zoom, saved zoom and splitter settings, and right-aligned inspector toggles are unchanged.

Checked in Chromium at desktop and phone widths, with the console open, after moving the splitter, at 80% UI scale, and in Fit and 1× modes.
