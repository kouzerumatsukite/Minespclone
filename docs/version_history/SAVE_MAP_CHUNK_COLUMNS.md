# V61h — Chunk-column save-map resolution

**Recorded ZIP timestamp:** 2026-12-03 06:54:44 (timezone unspecified; `SAVE_MAP_CHUNK_COLUMNS.md` entry in the V61h full archive).


## Problem

V61f/V61g painted a whole 32x32-voxel region with one color. This hid the spatial distribution of edits and made small changes appear as large squares.

## Map granularity

The map now paints one horizontal chunk column per cell. A chunk column is 8x8 voxels in XZ and spans the world's vertical subchunks. At the finest map scale (1 voxel per pixel), that column is rendered as an 8x8 pixel square. At coarser scales, multiple chunk columns aggregate into pixels. The map remains square and keeps the same adaptive scale and 96x96 maximum.

The map is not voxel-status-resolved: persistence records are stored per 8x8x8 subchunk, while the LCD map is two-dimensional. The four vertical subchunk records sharing one XZ chunk column are therefore folded into one cell. In V61h the strongest status won in this order: `Yellow > Red > Green > Black`. V61j supersedes this status model with the four-stage lifecycle described in [SAVE_MAP_LIFECYCLE.md](SAVE_MAP_LIFECYCLE.md).

## Record status

For each region file, the map examines its 64 R55 record keys (16 XZ chunk columns × 4 vertical subchunks):

- V61h: a record present in `_dirty.r55` is yellow (pending compaction).
- V61h: a record present in the indexed `.r55` snapshot or recovery backup is green (compacted).
- V61h: a resident RAM chunk column with any dirty vertical subchunk is red.
- V61h: no corresponding record or resident dirty data is black.
- V61h: a record lookup error is shown red rather than silently appearing empty.

This means a region can display multiple colors simultaneously, and a partially dirty column can coexist with compacted records at other vertical levels. Existing R55 files and record encodings are unchanged.

## Incremental rendering

The V61g packed map and changed-span LCD renderer are retained; V61j expands map packing to 3 bits per pixel. Only pixels whose chunk-column-derived status changes need to be transmitted after the initial draw or a geometry change.

## Tests

- `save_map_test.cpp`: 8x8 chunk-column cells, adjacent-column separation, negative world coordinates, coarse aggregation, priority, and incremental diff runs.
- `native_test.cpp`: dirty overlay record status versus compacted snapshot record status, alongside existing storage, compaction, fault-injection, and save-progress tests.

Arduino firmware compilation and physical LCD validation remain hardware-side checks.
