# V64f — V64 R5: the next ring shift's edge is saved ahead
**Timestamp:** 2026-12-13 15:10 WITA (UTC+08:00)
Sixth milestone of V64 (ROADMAP §8, R5). A ring shift drops one edge of the window; before V64f it saved every
dirty subchunk on that edge synchronously inside the physics step (`[STALL] shift`).

## Change
- **`saveQueueEdgeColumn()` (`storage.h`):** when the player is off the centre column, the window edge on the far
  side is the one the next shift drops (physics shifts at 8 blocks from either side). If both axes qualify, the axis
  whose shift line is nearer goes first. `serviceDirtySaveQueue()` saves a dirty column of that edge before its
  round-robin; pacing (one subchunk per 1.5 s) and the deferred verify are unchanged, so no extra flash writes:
  only the order changes.
- **FLASH FULL and the save back-off** keep priority: they refuse inside `saveOneDirtySubChunk()` for the edge too,
  and a shift that cannot save is still refused (V63be behaviour, unchanged).
- **Counters:** `shiftWorldRing()` counts the dirty subchunks it still had to save; the queue counts edge saves.
  Both on the second `[RESIDENCY]` line: `edge-presaves=.. shift-saves=..`.
- **Incoming edge summaries (R2):** already done since V64c: the shift drops the incoming edge's summaries and the
  streaming tick recomputes one column per tick, nearest first. Nothing new here.

## Default chosen
"Moving toward an edge" is read from the position (off the centre column), not the speed: standing still near an
edge costs nothing extra, because the queue would have saved those edits anyway, only later.

## Validation (host)
- `streaming_failure_test` `edgePresave`: three edits, two on the outgoing edge, one in the middle. Prepared: the
  queue cleans both edge columns in 1.8 s of simulated time while the middle one waits, then the shift saves
  **0** subchunks. Unprepared (same edits, no queue): the shift saves **2**.
- The other streaming failure scenarios (failed victim save, FLASH FULL style refusals, ring shifts with failing
  chunks) and `tests/ui/run.sh` pass.

## Cost
- Probe build (V64e against V64f): DRAM **+2 B** (two 16-bit counters, partly in padding), IRAM 0, flash code
  about +0.2 KB.

## Hardware
Not yet flashed. Build or dig near the window edge, then walk away from it across a shift: `[STALL] shift` should
stay small, `shift-saves=` 0 and `edge-presaves=` counting up.
