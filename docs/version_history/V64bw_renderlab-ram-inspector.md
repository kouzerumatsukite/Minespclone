# V64bw — Show live RAM accounting in Render Lab

**Timestamp:** 2026-12-21 21:25 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The inventory counts actual loaded records, not reserved or split pool slots. The total includes static buffers, stack and allocator reserve, but excludes JavaScript, graphics-driver and other browser memory. Device firmware is unchanged.
