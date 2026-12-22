---
title: Apply compact H-Sweep shared cache and Render Lab comparison modes
summary: H-Sweep uses eight row tiles plus 64 shared packet-start proofs on device; exact slot invalidation and host-only Off/8-row/64-shared plus Plane Off/16-row/Shared selectors.
---
The selected compact history cuts measured packet-start fills from 8,835 to
178 without changing the textured frame. Device cost is 816 B static RAM
and unchanged compiler stack frame; NoSDK espemu H-Sweep 174.93 to 180.32
ms in one frozen scene (slower, not a speedup). The prior large cache
configurations remain host research build flags. Plane firmware defaults
unchanged; browser cache controls and sibling-identity safety validated.
