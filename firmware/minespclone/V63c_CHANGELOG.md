# V63c — Dirty Tracking & Verified Persistence

- Add one-record-at-a-time dirty commit helper with a fixed 256-byte source snapshot.
- Verify every appended R55 record by reading it back through `scanDetailed()` and comparing the decoded 256-byte payload.
- Clear each dirty bit only after verified persistence and confirmation that live voxel bytes still match the saved snapshot.
- Retain dirty state after mkdir, append, read-back, decode, or data-change failures; log the precise failure stage.
- Add an allocation-free rotating background save cursor, rate-limited to one subchunk commit per 1500 ms by default.
- Service background commits after rendering in both gameplay and menu loops, so saves continue while paused; skip active benchmark captures.
- Preserve synchronous forced flush behavior for explicit world saves and eviction, now with read-back verification.
- Log compressed record bytes, raw bytes, stored/raw percentage, verification result, and save duration.
- Preserve all persistent formats and `EngineConfig` layout.

## Validation

- ZIP integrity and source structural checks pass.
- Host-side persistence model tests cover verified commit, append failure, verification failure, empty-chunk save, and live-data-change retention.
- Full ESP8266 Arduino cross-compilation and hardware/power-loss tests are not claimed.
