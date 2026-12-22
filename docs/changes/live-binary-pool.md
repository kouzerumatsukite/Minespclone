---
title: Integrate exact 120-byte binary subchunks into live storage
summary: Add an opt-in exact binary resident tier in the existing paired pool, with allocation-safe promotion and binary-aware render, save and inspector paths.
---
`/set chunks binary true` enables the experimental tier for new loads and edits; `false` disables new binary allocation while existing records remain valid until eviction/reload. Default off pending ESP8266 gameplay measurements. Exact binary has 64 B selectors, 22 B occupancy summaries and two 8-bit IDs in one 120 B unit. Current R55 raw storage uses 4-bit IDs; widening the raw/world format is separate. Existing 240/360 B formats and save format remain intact.

Pair indexes stay their existing width. Two-bit tags per layer add 1 B/XZ column on ESP8266 and 2 B on wide builds including alignment. The four whole edit pairs are reserved for normal loads. A binary half can grow in place when its own sibling is free and the result fits a packed pair; other promotions stage replacement before releasing old ownership. Relocation stays disabled.

## Validation
- Live native tests for independent halves, binary-to-packed/extended promotion, fragmentation, dirty-save failure and retry, all-air release, whole-pair edit reserve, ownership audit and framebuffer equality in all four renderers.
- Browser binary/compact/extended RAM and voxel inspector tests; existing scene format preserved.
- Full host C++ and menu suites, standalone WASM inspector/limits tests, sanitizer regression and local NoSDK compilation passed.
- Actual NoSDK in espemu: 192 → 204 exact residents at 212 pairs; Plane AoS 6.20 → 5.93 FPS in short live streaming run. See [full report](../LIVE_BINARY_POOL.md). Physical hardware remains untested.
