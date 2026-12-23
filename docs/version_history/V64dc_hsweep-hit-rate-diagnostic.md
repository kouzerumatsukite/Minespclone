# V64dc — Show H-Sweep cache hit rate and per-column reuse

**Timestamp:** 2026-12-22 17:40 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

H-Sweep's existing tile diagnostics show counts; the new weighted ratio and
column graph make it easier to distinguish cold caches at packet starts from
otherwise high hit rates. The renderer's RGB legend correctly names the gray
fine occupancy and blue slice fills. Browser-only scratch is reused, with no
new render pass. Actual WASM regression compares all pixels, counts and scene
mode selection, including no-lookups rays, interlace and Fog.
