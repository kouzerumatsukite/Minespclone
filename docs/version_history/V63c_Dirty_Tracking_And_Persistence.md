# V63c — Dirty Tracking & Verified Persistence

## Dirty-state contract

- The existing four-bit `ChunkColumn::dirty` mask remains independent of the residency state and nonempty/slot mask.
- A dirty bit represents the current logical contents of one vertical subchunk, including a known-empty subchunk after edits remove its last voxel.
- Persistence snapshots the 256-byte raw voxel payload before encoding. Empty subchunks are persisted as the existing zero-payload R55 record.
- A dirty bit is cleared only after `regionstore::append()` completes, `scanDetailed()` reads the record back successfully, the decoded 256-byte payload matches the snapshot, and the current live payload still matches that snapshot.
- Append, read-back, decode, or comparison failures leave the dirty bit set for retry. If live data changes during a save, the older snapshot is committed but the bit remains dirty.

## Cooperative save queue

- `serviceDirtySaveQueue(nowMs)` uses a rotating cursor over active chunk columns; it allocates no queue and performs at most one dirty subchunk commit per call.
- The default background interval is 1500 ms (`MINESPCLONE_DIRTY_SAVE_INTERVAL_MS` can override it).
- The gameplay and menu loops service the queue after rendering, so pending edits continue saving while paused; benchmark captures are skipped.
- Explicit world save and eviction continue to use `saveColumnIfDirty()`, which drains one verified subchunk record at a time and fails closed if any commit cannot be verified.

## Telemetry

Successful commits log stored R55 bytes (10-byte record header plus compressed payload), raw 256-byte size, stored/raw percentage, verification status, and elapsed microseconds. Failures identify the chunk and stage (`mkdir`, `append`, or `verify`). A committed older snapshot is logged while retaining the dirty bit.

## Compatibility

- No `EngineConfig`, EEPROM, world metadata, R55 record, snapshot index, overlay, or region-index format changes.
- Existing `saveColumnIfDirty()` call sites remain compatible.
- No additional per-column or per-slot RAM metadata; the queue uses two scalar cursors/timestamps.
- SSD1306 UI remains untouched.

## Validation status

Source-level checks and host-side persistence model tests are required for this patch. ESP8266 cross-compilation and hardware flash/power-loss testing remain separate validation steps.
