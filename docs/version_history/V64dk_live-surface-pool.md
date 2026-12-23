# V64dk — Opt-in exact 120 B surface and sparse exceptions

**Timestamp:** 2026-12-23 10:12 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Integrates the #126 survey into the actual pool (#144), independently of
world-height and R64 work. Runtime console `/set chunks surface off|0|3|full`
selects an experimental cap and is off by default. Existing half records
remain readable after disabling it. Full cap preserves all voxels using up
to 14 ordinary or 11 surface overrides, with exact occupancy summaries.

See [LIVE_SURFACE_POOL.md](../LIVE_SURFACE_POOL.md) for real streaming,
stack-accounted host comparisons, raw CSVs and ESP8266 NoSDK espemu results.
No change to saved world metadata or R55, and no automatic cap decision.
Physical board timing/stack validation pending.
