# V64g — V64 R6 and R7 measured on the host: neither adopted
**Timestamp:** 2026-12-13 15:25 WITA (UTC+08:00)
The last two V64 milestones are measure-first experiments: adopted only if numbers show they are worth their
complexity and memory. This version adds the measurement and records the decision. Firmware is unchanged apart from
the version string.

Tool: `tests/cpp/residency_experiments.cpp` (host only, not in `run.sh`, about 2.5 s):
```
g++ -std=gnu++17 -O2 tests/cpp/residency_experiments.cpp -o residency_experiments -lm && ./residency_experiments
```
Every preset at the newest generator version it exists in (gen 7), seeds 1, 0x1234ABCD, 0xDEADBEEF, world height 32.

## R6: shared uniform slabs
Counts subchunks over 12×12 columns per seed: empty, one block kind in all 512 cells (uniform), or mixed. Also the
5×5 window around the spawn column, where a uniform subchunk is a pool slot a shared slab would save.

| Preset | Empty | Uniform | Mixed | Uniform in the 5×5 window |
|---|---|---|---|---|
| Plains | 48.0 % | 0.0 % | 52.0 % | 0 of 50 |
| Hills | 37.2 % | 0.0 % | 62.8 % | 0 of 66 |
| Mountains | 8.7 % | 3.8 % (stone) | 87.5 % | 0 of 81 |
| Superflat | 75.0 % | 0.0 % | 25.0 % | 0 of 25 |
| Riverlands | 35.1 % | 0.2 % (stone) | 64.6 % | 1 of 69 |
| Desert | 54.2 % | 0.0 % | 45.8 % | 0 of 43 |
| Snowlands | 46.9 % | 0.0 % | 53.1 % | 0 of 55 |
| Ocean | 50.0 % | 0.0 % | 50.0 % | 0 of 50 |
| Mixed | 41.0 % | 0.3 % (stone) | 58.7 % | 0 of 53 |
| **All** | 44.0 % | **0.5 %** | 55.5 % | **0.2 of 55** on average |

With 32-block worlds, the surface, caves and ores reach into almost every subchunk below the sky: a shared slab
(344 B each, plus copy-on-write in `worldSetVoxel`) would save about 0.2 pool slots. **Not adopted.** Empty
subchunks already take no slot.

## R7: hierarchy above the subchunk
In the same 5×5 × 4 window: how many 2×2-column × 1-subchunk groups (3×3×4 = 36 per window, 108 over the three
seeds) are completely empty, and a model ray march from the window centre (eye above the ground, pitch −0.12,
about 70° across, 128 × 96 rays, 8 headings) two ways: skipping an empty subchunk in one step (as HDDA does now),
and also skipping an empty group in one 16-block step.

| Preset | Empty groups | Empty-space steps per ray | All steps per ray |
|---|---|---|---|
| Plains | 48 / 108 | 0.82 → 0.67 (−18 %) | 16.2 → 16.1 (−0.9 %) |
| Hills | 28 / 108 | 1.02 → 0.93 (−9 %) | 16.8 → 16.7 (−0.6 %) |
| Mountains | 12 / 108 | 0.66 → 0.62 (−6 %) | 16.4 → 16.4 (−0.2 %) |
| Superflat | 81 / 108 | 1.52 → 0.98 (−35 %) | 11.3 → 10.8 (−4.7 %) |
| Riverlands | 26 / 108 | 0.89 → 0.75 (−15 %) | 16.9 → 16.8 (−0.8 %) |
| Desert | 58 / 108 | 0.95 → 0.70 (−26 %) | 15.8 → 15.5 (−1.6 %) |
| Snowlands | 47 / 108 | 1.37 → 1.04 (−24 %) | 13.7 → 13.3 (−2.4 %) |
| Ocean | 54 / 108 | 1.07 → 0.74 (−31 %) | 14.1 → 13.8 (−2.3 %) |
| Mixed | 49 / 108 | 0.30 → 0.26 (−13 %) | 19.3 → 19.2 (−0.2 %) |

This is a model, not the renderer: it walks cell by cell inside non-empty subchunks, where HDDA uses its 4×4 and
2×2 summaries, so "all steps" is too high and the real share would be somewhat larger. Even so, a ray crosses only
0.3..1.5 empty subchunks on average and the group skip removes at most about half a step per ray. The memory is
small (36 bits), but the renderer change is not: every traversal would need a third level. **Not adopted on these
numbers.** If wanted, the board check is Benchmark with `TRAVERSAL_PROFILE` on Superflat (the best case), as the
ROADMAP says; it may move to V65 (performance laboratory).

## Cost
None in the firmware.
