---
title: Render Lab flight sprint and sky cloud buttons
summary: Allow forward double-tap sprint during free-fly without descending, and make Off/Fast/Fancy clouds a one-click segmented selector.
---
The Render Lab forward sprint gesture now boosts horizontal free-fly movement by the same 7.8/5.5 factor as walking. The existing Shift descend and Space ascend controls retain their original vertical speed; backward or pure strafe gestures do not sprint. Physical firmware inputs retain their previous behavior because the optional independent fly-sprint request defaults false.

Sky clouds now uses three mutually exclusive Off, Fast and Fancy buttons styled like the Play / Select ray segmented selector. Each click updates the live engine immediately and highlights the actual value. Working-world browser preferences retain the selected cloud mode.

## Validation
- Real WASM forward and diagonal touch/keyboard sprint, level flight, backwards and strafe exclusions, unchanged Shift descend with and without sprint.
- Actual WASM Render Lab UI segmented mode switching and preference restoration in the DOM regression.
