# V63b — Cooperative Loading & Diagnostic Logs

## Cooperative generation

`update3DChunkStreaming()` retains its existing per-update `max_loads_per_tick` bound. Terrain generation now yields after each 8-column Z row, and tree candidate traversal yields once per candidate row. Region scan, codec encode/decode, and record checksum paths already yield internally. This reduces long uninterrupted work sections without changing terrain output or the R55 storage format.

World creation and continue still request a large initial streaming pass; they are not converted into a persistent multi-frame boot state machine in this stage.

## Coordinate convention

- Chunk coordinates in logs are global subchunk coordinates `(gx, sy, gz)`. X and Z identify 8x8 horizontal chunk columns; Y is the vertical subchunk index.
- Region coordinates are `(regionCoord(gx), regionCoord(gz))`, using the existing 4x4 chunk-column R55 region mapping.
- Slot IDs are physical indices in `subchunk_pool`, not persistent storage keys.

## Log events

```text
[region] loaded rx,rz flash N B (snapshot A + overlay B + backup C)
[region] generated rx,rz (no stored region files)
[region] unavailable rx,rz (LittleFS offline)
[chunk] loaded gx,sy,gz region rx,rz flash N B (raw 256 B, overlay|snapshot|backup) in T us
[chunk] empty gx,sy,gz region rx,rz flash N B (raw 256 B)
[chunk] generated gx,sy,gz region rx,rz in T us
[chunk] generated-empty gx,sy,gz region rx,rz in T us
[chunk] saved gx,sy,gz region rx,rz flash N B raw 256 B
[slot] loaded|generated|allocated-edit chunk gx,sy,gz region rx,rz at slot id N
[slot] released|released-empty chunk gx,sy,gz region rx,rz at slot id N
[pool] eviction candidate chunk gx,sy,gz free=N/M heap=N B
```

The chunk `flash N B` count is the exact R55 record length: its 10-byte record header plus compressed payload. The corresponding uncompressed voxel payload is 256 bytes. Empty records may contain only the 10-byte header and represent 256 zero bytes.

Region inventory logs report file sizes, not bytes attributable to the individual chunk. A region file may contain many chunk records. The recent-region de-duplication table is fixed-size and allocation-free; a region may be reported again after it ages out of that small table.

## Failure and pressure events

- Storage read failure, generation failure, pool reserve deferral, and pool-empty deferral are logged with chunk coordinates.
- Emergency eviction logs the selected candidate and current free-slot/heap values before the slot release event.
- All events use `platformLog()`, so V62w/V62x persistent session recording captures them when recording is enabled.

## Compatibility

- No changes to `EngineConfig`, EEPROM layout, world metadata, R55 record encoding, or region index layout.
- `regionstore::scan()` and existing `regionstore::append()` call sites remain compatible.
- SSD1306 UI is untouched.
