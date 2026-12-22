---
title: Make the horizontal streaming window an engine setting
summary: Move Horiz Size out of New World into Engine Settings; Continue uses the selected feasible width and preserves the global player position and saved edits.
---
The device settings no longer use the saved width as a resolver constraint. Saving and returning to the menu flushes the current world before a new window is allocated on Continue. The existing metadata layout is retained; offsets and local coordinates are rebased on a width change. Render Lab snapshot imports explicitly retain their scene framing.

Closes #127.

## Validation
- Host regression for grow/shrink/resize, player coordinates, saved edit and insufficient-memory retry.
- Device menu snapshots and profile resolver updated.
- Device/hardware validation pending.
