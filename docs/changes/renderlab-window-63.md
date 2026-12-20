---
title: Extend the Render Lab window to 63 chunks
summary: Render Lab supports a 63×63-chunk window, with wide coordinates in both Plane renderers and saved scenes.
---
The Render Lab window can cover 504×32×504 blocks, or 15,876 subchunk
positions. The default remains 31 chunks per side and the browser pool cap
stays at 3,844 slots; a larger window does not imply every position is
resident. ESP firmware and Device Simulator limits are unchanged.

The WASM Plane SoA and AoS caches and resume coordinates handle positions past
255 blocks without wrapping. Non-browser targets retain their existing narrow
lane and cache layout. Portable scene settings accept up to 63 columns.

## Validation
- Rebuilt the freestanding Render Lab WASM.
- Tested resize, inspector bounds, Plane rendering above coordinate 255, and saved scene round trips.
- Opened the standalone HTML in Chromium and changed the numeric control to 63.
