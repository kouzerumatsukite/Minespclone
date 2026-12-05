# V62n — Storage and Compaction Separation

## Intended lifecycle

### Ordinary Save / initial world save

1. Discover the world and current RAM-dirty columns.
2. Append dirty subchunk records into each region's `_dirty.r55` overlay.
3. Commit `meta.bin` atomically.
4. Return successfully without compacting snapshots.

This keeps routine record writes append-only. Overlay growth is accepted while the world remains active.

### Quit / Stop World

1. Flush remaining RAM-dirty columns into their overlays.
2. Release voxel and renderer working memory.
3. Commit the latest world/player metadata.
4. Compact dirty region overlays into immutable `.r55` snapshots using temporary heap workspace.
5. Return to the menu.

Only the quit path passes `release_world_memory_after_flush=true`, so this is the only path that runs `compactWorld()`.

## Torn append tail recovery

When `indexDirty()` encounters an incomplete final record, it retains the end offset of the last complete, checksum-validated record and sets `CacheEntry::torn`.

`append()` now handles this case without invoking `compact()`:

- Open the dirty overlay with `r+`.
- Truncate to the validated prefix length (`CacheEntry::end`).
- Verify the resulting size.
- Close the repair handle and append the new record.

A full-sized record with an invalid header or checksum is not treated as a torn tail and remains a hard error. This preserves the prior fail-closed behavior for non-tail corruption.

## Memory ownership

- `CompactWorkspace` (984 bytes): allocated from heap only while one region is being compacted; freed automatically on all function exits.
- `DirtyRegionRef[]`: existing per-world compaction ordering array, already heap allocated and freed by `compactWorld()`.
- `RegionReadScratch` (536 bytes): remains a shared static scratch area because ordinary append indexing and save-map snapshot scans also need it outside compaction. It is not held exclusively for compaction.

The workspace lock rejects re-entry. The compaction workspace is allocated before any compaction file operation; if allocation fails, the transaction does not start and the dirty overlay remains available for retry.
