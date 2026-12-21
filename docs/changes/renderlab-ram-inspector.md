---
title: Show live RAM accounting in Render Lab
summary: Show actual compact and extended chunk counts, occupied and allocated pool bytes, window metadata, and total WASM linear memory in the Chunk Inspector.
---
The inventory counts actual loaded records, not reserved or split pool slots. The total includes static buffers, stack and allocator reserve, but excludes JavaScript, graphics-driver and other browser memory. Device firmware is unchanged.
