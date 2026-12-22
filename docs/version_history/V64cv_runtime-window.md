# V64cv — Make the horizontal streaming window an engine setting

**Timestamp:** 2026-12-22 09:44 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The device settings no longer use the saved width as a resolver constraint. Saving and returning to the menu flushes the current world before a new window is allocated on Continue. The existing metadata layout is retained; offsets and local coordinates are rebased on a width change. Render Lab snapshot imports explicitly retain their scene framing.

Closes #127.

## Validation
- Host regression for grow/shrink/resize, player coordinates, saved edit and insufficient-memory retry.
- Device menu snapshots and profile resolver updated.
- Device/hardware validation pending.
