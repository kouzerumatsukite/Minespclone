---
title: Carry H-Sweep occupancy slices across packets and first-column frames
summary: Render Lab reuses exact Y-slices across 16-ray packets and revision-checked x=0 history across rows and frames; warm reference hit rate 89.1% to 97.1%, x=0 reaches 100%. Firmware keeps the existing eight-entry cache.
---
The browser-only row and first-column caches use current ring identity and
slot/half revisions to prevent stale hits after edits, shifting and allocation.
Plane history also distinguishes binary siblings sharing one slot revision.
Actual WASM output and ray event counts match the original. NoSDK 16/32/64
tile trials showed diminishing returns; preserve the eight-tile device
configuration and document 41,216 B browser-only static scratch.
