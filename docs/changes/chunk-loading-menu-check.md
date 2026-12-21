---
title: Correct the Chunk Loading host menu check
summary: Give the nine-entry scrolling Chunk Loading page its own test expectation, preserving Swap Guard and Back.
---
The test separates total menu entries from the number of rows that fit in the viewport, checks Swap Guard and Back explicitly, and retains the eight-entry limit for its other pages. Firmware, web runtime, and menu snapshots are unchanged.
