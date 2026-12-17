# V64d — V64 R3: view- and demand-aware load order (Engine > Load Order)
**Timestamp:** 2026-12-13 14:50 WITA (UTC+08:00)
Fourth milestone of V64 (ROADMAP §8, R3). The streaming scan still makes one pass over the window per load step,
but picks the smallest (class, distance) instead of the smallest distance.

## Order (`firmware/minespclone/world.h`, `streamOrderPrepare` / `streamOrderClass`)
1. **Protection bubble:** the body box of `worldPlayerProtectionBounds()`, plus the subchunk under the feet, plus
   where the body will be in 0.5 s at the current speed (at most one subchunk ahead).
2. **Demand:** the subchunks the rays met first in the last frame (R1 bitmap). A ray asks only for the first unloaded
   subchunk on its path, with Unknown chunks on Air or Fog; once it is in, the next frame asks for the one behind.
3. **View cone, surface first:** window columns within yaw ± (horizontal half FOV + 0.35 rad), integer dot product
   in XZ, squared so no square root; the 3×3 columns around the player always count. Inside it, subchunks holding
   the column's terrain range (R2 summary: lowest terrain .. highest possible block) before the others. A column
   without a summary yet counts as surface.
4. **The rest.**
Nearest first inside each class. The retry lane, Stream Budget, soft-low heap mode and `LOAD_QUEUED` are unchanged.

**Explicit demand (default chosen here):** no engine system asks for subchunks asynchronously today. Spawn preload,
camera restore and the simulator load synchronously; what physics needs is the protection bubble (class 1). So
class 2 is fed by the rays only; a later request API can set bits in the same bitmap.

## Two changes R3 needed
- **Physics protection only for the bubble.** Every load made in the physics tick was marked "physics asked for it"
  and could not be evicted for 2 s. With far loads first, those far subchunks locked the pool and the bubble could
  not get a slot (the host test showed whole-screen holes for 20 frames). With Load Order View, loads outside the
  bubble in the physics tick are logged as `source=physics-ahead` and get no such protection.
- **One clock for that protection.** It used `millis()` while the rest of the scheduler uses `worldNowMs()`. On the
  board they are the same clock; on the host the benchmark runs on a test clock, so `millis()` kept every physics
  load protected for the whole run. Both now use `worldNowMs()`. This changes the host benchmark for the old order
  too, so the comparison below reruns the old order in the same build.

## Settings
Settings > Engine > Load Order: **View** (default, the order above) or **Nearest** (the V63 order, to compare on the
board). EEPROM +22 (it sat at +23 while V63hn kept clouds at +21) (`0xA0 | value`; erased = View). `[RESIDENCY]` gains a third line
`load-order=view loads bubble=.. demand=.. cone-surface=.. cone=.. rest=..`; Memory view > World pool > Loads
b/d/v/r (bubble / demand / view cone / rest, `N ` in front with Nearest).

## Validation (host)
- `residency_path_test.cpp` `loadOrder()`: with View, the subchunk under the feet loads first, then the one ahead
  that the rays asked for beats one equally near behind the player, and the next frame asks for the subchunk behind
  it on the same rays (and not before). With Nearest, the one behind loads first (the V63 scan order).
- The walk / turn / dig benchmark now runs both orders, 80 ms frames, holes per frame (average):

| Pool | Phase | Nearest | View |
|---|---|---|---|
| 28 | settle | 749.9 | **62.2** |
| 28 | walk | 165.0 | **104.5** |
| 28 | turn | 1016.5 | **801.2** |
| 28 | back | 358.5 | **125.5** |
| 20 | settle | 1181.0 | **504.3** |
| 20 | walk | 463.1 | **222.8** |
| 20 | turn | 1766.8 | **1417.7** |
| 20 | back | 632.7 | **558.4** |

  Holes per frame drop in every phase. Shift and turn fill times are the same (with 20 or 28 slots neither the
  incoming edge nor the turned view ever fills completely: the pool cannot evict what it would need to; that is
  R4). Thrash stays low (4 % walk at 28 slots in both). The 104-slot control is as before.
- `streaming_failure_test`, `spawn_pool_retry_test` and `tests/ui/run.sh` pass; menu goldens updated for the new
  Engine row only.

## Cost
- Probe build (V64c against V64d): DRAM **+10 B** (loads per class), IRAM **−5 B**, flash code about +2 KB.
  `StreamOrder` (about 64 B on the ESP8266) is on the stack of the streaming tick. Per tick: one cone pass over
  the window columns (36 on the ESP8266) with integer multiplies, one `sqrtf` and two `cosf`/`sinf`.

## Hardware
Not yet flashed. On the board, play the V64a path with Load Order View and Nearest and compare `[RESIDENCY]` holes
per frame, `[STALL] tick` and fps.
