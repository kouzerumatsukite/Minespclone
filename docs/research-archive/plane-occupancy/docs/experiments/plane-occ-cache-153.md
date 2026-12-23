# #153 Plane AoS occupancy cache (experiment, not for integration)

Claude continuing Terra's #153 work after Terra's session ended. Terra's patch was not in the repo, so this is a
**reconstruction from her description**, not her patch. Base `739c68bef25a50eb2796a6bc62eb2e307aa38a2c` (V64db).

## What it is
Plane AoS only. A frame-local, 64-entry direct-mapped cache of the 8-bit vertical occupancy
(`chunkVertical`) of one (x, z, y>>3) cell. A set bit means the voxel is occupied, so the hierarchy walk
`hddaChunkEmptySize` is skipped and `chunkVoxel` is read as before. Runtime switch `plane_occ_cache_on`
(`PLANE_OCC_CACHE_DEFAULT`) exists only so the test can diff on/off. Default renderer IDs, RenderLab untouched.

## Correctness (native host, ASan+UBSan)
`tests/cpp/plane_occ_cache_test.cpp`: AoS cache off vs on, same world state, pixel compare.
816 frames, presets 2/3/4/6 seed 42, 12 views x {24,128 steps, fog on/off, interlace}, 4 rounds of 150 random
carve/place edits (1,994 accepted), 3 streaming hops that evict and reuse slots, and two world resets (seed 7)
with reused slot numbers. Zero differing pixels.
`g++ -std=gnu++17 -O1 -g -fsanitize=address,undefined -DENGINE_SMALL_POOL -I. tests/cpp/plane_occ_cache_test.cpp -o t -lm`
Why stale entries cannot change pixels: a cache hit only forces `size=0`, and the voxel is then read from the
live column with `chunkVoxel`. A wrong hit costs time, never a different pixel. (Mutants that corrupt the
cached bit therefore survive the test, by design; the test proves output equality, not cache hit quality.)
Hit events and ray-step counts were not compared, only pixels.

## Emulator (espemu, NoSDK 160 MHz, GCC 13.2, frozen Riverlands 9x9, interval averages, no board)
| Build | VSweep | Plane SoA | Plane AoS | H-Sweep | H cmiss/frame |
|---|---:|---:|---:|---:|---:|
| baseline | 76.96 | 145.86 | 124.89 | 180.78 | 1,201 |
| cache | 77.52 | 146.68 | 127.07 | 185.46 | 4,232 |
| cache + runtime flag | 77.56 | 146.70 | 127.10 | 212.72 | 20,282 |

Size (IRAM/DRAM/IROM B): baseline 29,792 / 11,944 / 377,180. Cache 25,580 / 11,944 / 382,068 (Terra: 25,616 / 11,944 / 382,236).
Plane AoS itself is +1.7% slower, matching Terra. The unchanged H-Sweep moves +2.6% and then +17.7% only by adding
one runtime-flag byte. Cause: `renderHorizontalSweep` (2,856 B) overlaps 0 iCache sets of `chunkVoxel`/`__umulsidi3`
in the baseline and 7 + 1 sets in both cache builds (512 sets x 32 B direct mapped, espemu model).
A code-placement conflict, not cache logic. Not hardware evidence.
Raw files: /mnt/project-files/issue153/ (project files).
