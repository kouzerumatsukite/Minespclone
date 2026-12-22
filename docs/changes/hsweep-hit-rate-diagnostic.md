---
title: Show H-Sweep cache hit rate and per-column reuse
summary: Render Lab adds a fixed 0–100% Y-slice hit-rate view, actual hit/fill totals, and a column graph marking every 16-pixel packet; no firmware renderer change.
---
H-Sweep's existing tile diagnostics show counts; the new weighted ratio and
column graph make it easier to distinguish cold caches at packet starts from
otherwise high hit rates. The renderer's RGB legend correctly names the gray
fine occupancy and blue slice fills. Browser-only scratch is reused, with no
new render pass. Actual WASM regression compares all pixels, counts and scene
mode selection, including no-lookups rays, interlace and Fog.
