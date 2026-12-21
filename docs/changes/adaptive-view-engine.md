---
title: Adaptive view distance engine foundation
summary: Widen ray and Plane coordinates, allocate window metadata at runtime, and offer optional ESP32 PSRAM pool placement.
---
The engine accepts a runtime view distance request and keeps the existing
player protection, demand, eviction and save paths. Device selection and
preset persistence remain for the next integration.

## Validation
- Added host coverage for long rays, wide windows, ring shifts and allocation failure.
- WASM build and large-window resize checks passed. See [engine handoff](../VIEW_DISTANCE_ENGINE.md) for baseline comparisons and remaining validation.
