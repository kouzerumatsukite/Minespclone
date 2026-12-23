# V64dt — Default R55 idle-timeout save batching

**Timestamp:** 2026-12-23 16:56 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Preserve instant RAM edits, existing R55 files and verified synchronous
eviction and Save & Exit. Drain fairly across frames; never mark unsaved
edits durable. Periodic queue remains available with
`MINESPCLONE_SAVE_DEBOUNCE=0`. Movement and physical-board validation remain
pending. See [R55 save debounce](../R55_SAVE_DEBOUNCE.md) for raw benchmark,
explicit durability tradeoffs, and cut/reboot evidence.
