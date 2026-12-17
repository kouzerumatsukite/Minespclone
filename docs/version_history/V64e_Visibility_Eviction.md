# V64e — V64 R4: eviction keeps what is on screen
**Timestamp:** 2026-12-13 15:00 WITA (UTC+08:00)
Fifth milestone of V64 (ROADMAP §8, R4). R3 decides what loads first; R4 decides what a full pool gives up for it.
Before, the pool always gave up the farthest subchunk, which with a turned camera is often the one in view, so the
turned view never filled (V64d benchmark: turn fill "never" at 20 and 28 slots).

## Rule (`firmware/minespclone/world.h`, `evictForLoad`)
Used by both eviction points of the streaming tick (pool reserve, load fallback) when Load Order is View. Nearest
keeps `evictFarthestSubChunk()` unchanged, so the setting compares V63 loading and eviction with V64.
- **Never:** the protection bubble, the player protection envelope, a slot physics asked for in the last 2 s, a
  column whose flush failed lately (victim block), as before.
- **Never at or above the load:** a victim must rank below the subchunk being loaded in the R3 order (class, then
  distance). A subchunk the renderer read lately ranks as demand, so only a demand or bubble load nearer than it can
  take its slot. This makes the walk-up converge instead of trading one visible subchunk for another every tick.
- **Background loads never evict.** A load of class rest only fills free slots: trading one rest subchunk for
  another is churn. (Measured alternative: also stopping view cone loads from evicting removes the reloads but
  doubles the holes while walking, 104 → 245 per frame at 28 slots; rejected.)
- **Order among the allowed victims:** idle first (not seen lately and class rest), then clean before dirty (a dirty
  column has to be saved first), then the class furthest down the order, then the farthest.

## "Seen lately" (`firmware/minespclone/residency.h`)
The touched-slot bitmap of R0 is now always built (it was metrics-only). At each frame end it is ORed into one of two
18 B halves; every 8 frames, or after 1 s without 8 frames (menus, no display, slow frames), the other half is
cleared and becomes current. A slot counts as seen when either half has it: drawn in the last 8..16 frames. A slot
that just loaded counts as seen too, so a fresh view cone subchunk is not given up before it has been drawn.
`[RESIDENCY]` third line gains `evict unseen=.. seen=.. dirty=..` and the `[pool] evicted` log line names the
victim's class, seen and dirty flags and the class it was evicted for.

## Validation (host)
- `residency_path_test.cpp` `evictOrder()`: with a full 28-slot pool, a class-rest load never evicts, a demand load
  evicts one subchunk that was not seen lately and never a seen one; with every victim column but one edited
  (dirty), the victim comes from the one clean column.
- `streaming_failure_test`: pool exhaustion still evicts and settles (this caught the "seen" bits sticking when no
  frames are drawn; hence the 1 s turnover).
- Benchmark, holes per frame (average), Load Order View, V64d → V64e (Nearest is unchanged, see V64d):

| Pool | Phase | V64d | V64e | Notes (V64e) |
|---|---|---|---|---|
| 28 | settle | 62.2 | **37.4** | |
| 28 | walk | 104.5 | **103.7** | new edge filled 4/4 (V64d 0/4), thrash 4 % |
| 28 | turn | 801.2 | **126.4** | turned view filled in 0.8 s (V64d never) |
| 28 | back | 125.5 | **29.8** | |
| 20 | settle | 504.3 | **31.6** | |
| 20 | walk | 222.8 | **124.9** | thrash 14 % (Nearest 3 %) |
| 20 | turn | 1417.7 | **509.4** | the view still does not fill: 20 slots hold too little |
| 20 | back | 558.4 | **65.4** | |

  The cost at 20 slots is more reloads: subchunks on the view cone's surface that were loaded ahead of time get
  given up to demand loads and loaded again later (walk 11 reloads, thrash 14 %). With 28 slots or more it stays
  at 4..6 %.

## Cost
- Probe build (V64d against V64e): DRAM **+48 B** (plan 36 B: two 18 B halves, plus 4 B turnover clock, 6 B
  eviction counters, 2 B indices), IRAM **+5 B**, flash code about +1.4 KB. One extra pass over the window per
  eviction (at most 144 subchunks on the ESP8266), only when the pool is full.

## Hardware
Not yet flashed. On the board, with Load Order View: turn on the spot and watch the turn fill time on the second
`[RESIDENCY]` line; compare with Nearest; `evict seen=` should stay small next to `unseen=`.
