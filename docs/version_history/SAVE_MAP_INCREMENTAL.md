# V61g — Incremental LCD save-map updates

**Recorded ZIP timestamp:** 2026-12-03 06:26:46 (timezone unspecified; `SAVE_MAP_INCREMENTAL.md` entry in the V61g full archive).


## Behavior

- The first save-screen frame performs a full LCD redraw and initializes a retained 2-bit-per-pixel map cache.
- Subsequent map refreshes compare each new map row with the last transmitted map. Only changed horizontal runs are drawn, grouped by their new status color.
- Unchanged pixels and rows generate no map writes.
- The title strip and progress bar are independent display areas and can update without clearing or retransmitting the map.
- A new save operation invalidates the retained map cache so the initial screen is always reconstructed.
- A full redraw is also used if the map geometry changes.

## Compatibility

No region storage, scene, codec, or world metadata format changes. V61f save ordering, map aggregation and status priority are preserved.

## Validation

Native tests cover changed-run grouping, status transitions, and unchanged-row detection. Physical ST7735 transfer behavior and Arduino firmware compilation still require hardware/toolchain validation.
