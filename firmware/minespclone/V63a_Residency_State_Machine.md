# V63a — Residency State Model

## State encoding

Each XZ chunk column owns one byte of residency metadata. Four vertical subchunks each use two bits:

| Value | State | Meaning |
|---:|---|---|
| 0 | `SUBCHUNK_UNLOADED` | The current RAM window has no known resident result for this subchunk. It may not have been loaded yet, or it may have been evicted. |
| 1 | `SUBCHUNK_LOADING` | A load/generation operation currently owns the transition. A second attempt is rejected. |
| 2 | `SUBCHUNK_RESIDENT_EMPTY` | The subchunk was successfully read or generated and is known to contain only air. No voxel slab is allocated. |
| 3 | `SUBCHUNK_RESIDENT_DATA` | The subchunk is known and its nonempty voxel slab is resident in the pool. |

The state is deliberately about knowledge/residency, not persistence.

## Transitions

```text
UNLOADED -> LOADING -> RESIDENT_EMPTY
                    -> RESIDENT_DATA
                    -> UNLOADED       (read/generation/allocation failure)

RESIDENT_EMPTY -> UNLOADED            (eviction/window departure)
RESIDENT_DATA  -> UNLOADED            (save succeeds, then eviction)
```

`DIRTY` is stored independently in the column's four-bit dirty mask. A state transition does not clear a dirty bit. The existing save path must successfully append dirty records before eviction is allowed to discard resident data.

## Compatibility boundary

- Existing renderers continue to treat `UNLOADED` as air; no new missing-chunk visual is introduced.
- `worldSubChunkResidency(cx, sy, cz)` and `worldSubChunkIsKnown(cx, sy, cz)` expose the distinction to future systems. Coordinates are chunk-column coordinates inside the active streaming window, not absolute world chunk coordinates.
- `nonempty_mask` remains the fast renderer/pool-allocation mask. `RESIDENT_EMPTY` does not set it.
- `slot_idx[sy]` is valid only when the corresponding `nonempty_mask` bit is set.
- The 2-bit states fit in one byte per column. Existing 4-bit nonempty and dirty masks share one byte; total `ChunkColumn` size remains unchanged.

## Deferred work

V63b will introduce bounded cooperative generation/loading work. V63c will add explicit persistence dirty tracking/commit semantics. V63d will address eviction and restoration policy. This stage only establishes the state representation and synchronous transition boundaries.
