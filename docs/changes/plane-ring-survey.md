---
title: Measure Plane SoA and AoS ring-column pointer caches
summary: Document ten cache/wrap candidates and real NoSDK espemu results; retain the existing cache because reducing ring lookups did not materially improve frame time.
---
Native tests matched 48 framebuffer hashes per variant over 11,520 renders
and direct8 cut column resolutions by 72.4%. Actual frozen NoSDK benchmarks
show the original ring lookup already consumes only about 0.35% of CPU profile
hits. The larger caches add overhead; the best two-MRU variation improves frame
time by less than 0.4% in one scene. Keep existing firmware and browser renderer
unchanged. See [Plane ring cache survey](../PLANE_RING_CACHE_SURVEY.md) for
reproducible experimental code, raw CSVs, profiler and memory measurements.
