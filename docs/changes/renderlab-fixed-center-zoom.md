---
title: Keep the Render Lab zoom controls centered
summary: Pause is back beside Show console, with a fixed, centered Zoom control that stays under the pointer when the zoom or Fit mode changes.
---
The zoom buttons now sit in the center of the playground toolbar, independent of the canvas size. The readout has a fixed width, so changing between 4× and Fit does not move either adjacent button. On narrow screens the centered Zoom group gets its own row. Pause is back next to Show console, and the inspector buttons stay right-aligned.

Checked in Chromium at 1600 and 360 px: repeated clicks at the same pointer position, Fit toggling, and pausing did not move the zoom buttons.

Pages also now publishes after a successful assembly when all compiler jobs were intentionally skipped. A failed or cancelled assembly still blocks publication.
