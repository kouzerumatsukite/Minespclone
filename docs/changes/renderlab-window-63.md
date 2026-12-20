---
title: Extend Render Lab to 63 chunks and 1,024 ray steps
summary: Render Lab supports a 63×63-chunk window and a 1,024-step ray budget without changing device limits.
---
The Render Lab window can cover 504×32×504 blocks, or 15,876 subchunk
positions. The default remains 31 chunks per side and the browser pool cap
stays at 3,844 slots; a larger window does not imply every position is
resident. ESP firmware and Device Simulator limits are unchanged.

The WASM Plane SoA and AoS caches and resume coordinates handle positions past
255 blocks without wrapping. Non-browser targets retain their existing narrow
lane and cache layout. Portable scene settings accept the new limits.

The Max ray steps slider and exact input accept 1–1,024; the default stays
at 255. The browser budget and Plane lane counters are wide enough for the
extra steps. Long HDDA rays use real near-axis boundary distances, and wired
diagnostics keep all nine bits of the window-local coordinate. Terrain or
the world-window boundary can still end rays early.

## Validation
- Rebuilt the freestanding Render Lab WASM.
- Tested resize, inspector bounds, Plane rendering above coordinate 255, ray traversal beyond 255 in all four renderers, and saved scene round trips.
- Opened the standalone HTML in Chromium and changed the numeric control to 63.
