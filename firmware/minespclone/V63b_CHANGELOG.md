# V63b — Cooperative Loading & Storage/Pool Telemetry

- Add cooperative yield boundaries to terrain generation after each horizontal 8-column row, and to tree-candidate traversal once per candidate row. The existing streaming scheduler still bounds the number of subchunks attempted per update.
- Add detailed region-store scan metadata without changing the R55 wire format: source (dirty overlay, committed snapshot, or backup) and exact stored record size (10-byte record header plus compressed payload).
- Log region file inventory on first recent access: region coordinates and snapshot/overlay/backup flash file sizes. A region with no persisted files is identified as generated/fallback terrain; LittleFS-offline access is identified separately.
- Log chunk load/generation/empty outcomes with global subchunk coordinates, region coordinates, stored flash bytes, raw 256-byte size where applicable, source, and elapsed microseconds.
- Log physical pool-slot allocation, load, generation, release, and release-on-empty with chunk coordinates, region coordinates, and physical slot ID.
- Log dirty chunk persistence with exact appended R55 record bytes and represented raw payload size.
- Log emergency eviction candidates with free pool slots and current heap.
- Preserve `EngineConfig`, EEPROM, R55 record format, region index format, and renderer behavior.

## Validation

- Source-level checks verify that old `regionstore::scan()` callers remain source-compatible and existing `append()` callers remain compatible through its optional output parameter.
- Host codec round-trip and coordinate-boundary checks pass.
- ZIP integrity and source-diff checks pass.
- No Arduino ESP8266 cross-build or hardware test is claimed in this package.
