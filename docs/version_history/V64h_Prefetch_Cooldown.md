# V64h — V64 tuning: prefetch leaves recently evicted subchunks alone
**Timestamp:** 2026-12-14 07:57 WITA (UTC+08:00)
Follow-up to V64e (R4) for the owner's small pool (20 slots, 16 data slots after the 4 reserved edit slots).

## Problem
With Load Order View and a full 20-slot pool, walking reloaded 14..18 % of its loads within 30 s of evicting them.
The logs showed a ping-pong: a demand load (a subchunk a ray met first) evicts an unseen view-cone surface subchunk,
then cone-surface prefetch brings that subchunk straight back by evicting another, and so on. Load Order Nearest
reloaded about 3 %.

## Change
- **Prefetch cooldown (`world.h`):** while the streaming tick picks the next subchunk to load, a candidate ranked
  below demand (view cone surface, view cone, rest) is skipped when the pool evicted that same subchunk within
  `RES_PREFETCH_COOLDOWN_MS` (default 6000 ms). The bubble and ray demand are never held back, so anything the
  player stands in or looks straight at still loads at once.
- It reads the existing 8-entry recent-eviction ring that the reload diagnostics already keep, so no new RAM.
  That ring now stamps with the scheduler clock (`worldNowMs()`, the same as `millis()` on the board) so host
  runs measure it too.
- Load Order Nearest is unchanged.
- **Settings after the V63hn and V63hr merges:** V63hn's Sky clouds took settings byte +21 for a while; V63hr moved
  clouds to +23, so Unknown chunks (V64b) is back at +21 and Load order (V64d) at +22. Render would have had 9 rows with both Clouds and Unknown chunks, one over the
  8 rows `menuBuildItems` fills (the host menu snapshot overran its stack), so Unknown chunks moved to
  Settings > Engine, below Load order. `MENU_ITEMS` now has a compile-time check for more than 8 rows.

## Measured (host benchmark, `tests/cpp/residency_path_test.cpp`, Load Order View)
| Pool | Phase | Holes/frame before | after | Reloads before | after |
|---|---|---|---|---|---|
| 20 | walk | 126.2 | 119.6 | 18 % | 0 % |
| 20 | turn | 513.8 | 513.9 | 41 % | 35 % |
| 20 | back | 63.3 | 60.8 | 20 % | 10 % |
| 28 | walk | 107.4 | 107.2 | 5 of 110 | 0 |
| 28 | turn | 125.9 | 125.0 | 37 % | 28 % |
| 28 | back | 27.1 | 27.0 | 10 % | 0 % |

Cooldowns of 1000 and 3000 ms were also tried: 20-slot walk reloads 8 % and 1 %. 6000 ms was best everywhere.

## What it does not fix
At 20 slots a full turn on the spot still never fills. At the end of the turn all 16 data slots hold subchunks drawn
in the last second, and about 14 more visible subchunks are still unloaded: the view needs about 30 data subchunks,
which a 20-slot pool cannot hold. That is a capacity limit, not an ordering problem; 28 slots fill the turn in 0.8 s.

## Cost
0 B DRAM, 0 B IRAM, +87 B flash (probe build against V64g).

## Checks
`residency_path_test` and `streaming_failure_test` pass; `tests/ui/run.sh` passes.
