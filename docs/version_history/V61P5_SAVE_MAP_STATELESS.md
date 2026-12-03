# V61p.5 follow-up — Stateless save-progress map rendering

## Goal
Remove redundant static-RAM copies of the save-progress map while preserving the spatial progress display on the ST7735.

## Previous memory cost
- `save_progress_map`: `SAVE_MAP_BYTES` = 3,456 bytes (packed 3-bit status for 96×96 pixels).
- `save_ui_previous_map`: another 3,456 bytes used only to diff the new map against the last transmitted map.
- Combined static allocation removed: **6,912 bytes (6.75 KiB)**.

## New rendering path
- `SaveMapLayout` remains the compact geometry description (bounds, scale, square side, and offsets).
- `saveMapChunkColumnRect()` derives the screen-map rectangle for one world chunk-column directly from its world coordinates.
- Storage reads each region file's record statuses and emits orange/yellow/green rectangles directly; resident dirty columns are emitted red after overlay cells to preserve red priority.
- The TFT retains its own displayed pixels between updates. A full map refresh clears the map area and reconstructs it from on-disk region state plus the current RAM-dirty columns.
- Progress text and bar updates no longer need a map pointer. Incremental status changes draw only the affected chunk-column rectangle.

## Preserved behavior
- 96×96 maximum map and adaptive power-of-two scale.
- Black historical snapshots, orange pending dirty overlays, yellow active compaction, green completed compaction, and red resident RAM edits.
- Region record aggregation across four vertical subchunks per horizontal chunk column.
- Existing R55 files, save ordering, metadata format, and compaction transactions are unchanged.

## Validation
- All native C++ tests under `tests/cpp/` pass, including save-map geometry and full-world save/compaction progress tests.
- WASM build succeeds with the new no-buffer save UI adapter.
- Source scan confirms no `save_progress_map` or `save_ui_previous_map` static allocation remains in firmware.
- ESP8266 Arduino target compilation and physical LCD rendering/watchdog validation remain pending.
