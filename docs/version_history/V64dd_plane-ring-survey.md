# V64dd — Measure Plane SoA and AoS ring-column pointer caches

**Timestamp:** 2026-12-22 17:43 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Native tests matched 48 framebuffer hashes per variant over 11,520 renders
and direct8 cut column resolutions by 72.4%. Actual frozen NoSDK benchmarks
show the original ring lookup already consumes only about 0.35% of CPU profile
hits. The larger caches add overhead; the best two-MRU variation improves frame
time by less than 0.4% in one scene. Keep existing firmware and browser renderer
unchanged. See [Plane ring cache survey](../PLANE_RING_CACHE_SURVEY.md) for
reproducible experimental code, raw CSVs, profiler and memory measurements.
