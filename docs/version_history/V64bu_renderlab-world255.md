# V64bu — Extend Render Lab to a 255-chunk world window

**Timestamp:** 2026-12-21 21:11 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The WASM engine can allocate and inspect 260,100 subchunk entries. Plane cache keys and the streaming retry cursor support the wider grid, and portable scenes can preserve the new width. Wide windows bound the initial streaming work. The Chunk Inspector shows loaded and marked cells without drawing the unmarked unloaded grid; its dense Blocks mode remains available through 63 chunks per side.
