# Flash chunk cache (prototype)

Status: **source written, host tests, nosdk8266 firmware compiles, runs in espemu**. Never run on a board.
The ring cache (`flash_cache.h`) is not used by the engine. The speed experiment (`flash_mirror.h`) is behind `MINESPCLONE_FLASH_CACHE`, **off by default**; with it off the nosdk8266 build is byte-identical in size (IROM 399,996 B, IRAM 28,648 B, DRAM 12,832 B). Setting it on any build other than nosdk8266 is a compile error.

## Idea
Park decoded half records (`BinarySubChunk`, 120 B) in spare SPI flash and read them through the memory-mapped flash window, as PROGMEM is read, so more chunks stay resident than the RAM pool allows.

Code: `firmware/minespclone/src/world/flash_cache.h`. Test: `tests/cpp/flash_cache_test.cpp` (host array stands in for flash).

## Design
- Region of whole 4 KiB sectors inside the 1 MiB window (flash 0x000000..0x0FFFFF), after the program image and before LittleFS (0x200000 on nosdk8266). Default idea for nosdk8266: 0xC0000, 64 sectors (256 KiB, 2048 entries). `Nosdk8266::regionFits()` checks the window and `_irom0_text_end`.
- FIFO ring of 128 B entries (key, check word, 120 B record), 32 per sector. Programmed one entry at a time into erased flash, so no 4 KiB RAM buffer. A sector is erased only when the ring returns to it: 1 erase per 32 inserts. Evicted entries leave the RAM index first.
- RAM index: open-addressing table of `uint16_t` (2 B x 2 x entries, 8 KiB for 2048 entries; use fewer sectors on the Arduino build). Lookup compares the key word read from the window.
- Reads: `find()` returns a pointer into the window. Only 32-bit loads (`mappedByte`, `copyOut`, `flashBinaryVoxel`). `flashBinaryVoxel` answers plain records (mode 0) with two word loads; surface-exception records (mode != 0) are copied out and use `binaryVoxel()`.
- Body is programmed before the key word, so a power cut leaves an entry with key 0xFFFFFFFF that is never indexed. The index is RAM only, so the cache starts empty each boot (no stale chunks after the world changes; keys should still include a world id/revision when it is wired in).
- `insert()` reads the entry back through the window and counts `verifyFail`; this is the check for a stale cache window after a program/erase.

## Constraints and open questions (hardware, untested)
1. **Only the first 1 MiB is mapped.** Arduino images are ~917 KB, leaving little room; nosdk8266 (~430 KB) leaves ~500 KB. Remapping another MiB while code runs from the first is not possible. Arduino would need the free tail of its sketch partition and a backend using `spi_flash_write`/`spi_flash_erase_sector`.
2. **Window coherence after write/erase.** nosdk wrappers call `Cache_Read_Enable(0,0,1)` which flushes (per the repo's comments); the Arduino core is unverified. The read-back in `insert()` is meant to expose this.
3. **Erase stalls.** A sector erase blocks flash fetch for ~tens of ms; code in flash cannot run meanwhile, and IRQs are masked in the nosdk wrappers (USB host timing?). Needs to happen between frames. Programming 128 B is far shorter.
4. **Wear.** 2048-entry ring: every chunk insert costs 1/32 of an erase; 100k cycles per sector means ~3.2M inserts per sector, but a churning view could do a few per second, so cap insert rate before wiring it up.
5. **Speed.** Window reads that miss the 32 KiB cache cost a flash refill (1.9-7.6 us at 80/40/20 MHz in espemu), and ray loops read voxels at random. The profile shows rays at ~93% of a frame, so flash-resident chunks may slow rays. Measure with espemu's PROGMEM hit/miss profiler once it lands before connecting to the renderer.
6. IRAM on Arduino is almost full; keep the read path out of IRAM.

## Next steps
1. Hardware boot test on nosdk8266: insert 2048 entries, wrap, read all back, print counters.
2. Wire the pool eviction path to `insert()` and the miss path to `find()` behind a build flag.
3. Compare frame time with pool-only vs flash-extended view distance.

## Build option and speed experiment (`MINESPCLONE_FLASH_CACHE=1`, nosdk8266 only)
Build: `OUT_DIR=/tmp/fc MAIN_MHZ=160 FLASH_MHZ=40 EXTRA_CXXFLAGS=-DMINESPCLONE_FLASH_CACHE=1 bash platforms/nosdk8266/build-nosdk.sh`.
Region placement: the first sector after `_irom0_text_end` (the app image), so it can never overlap the app. The window ends at 1 MiB, so it can never reach LittleFS (0x200000) or EEPROM/RF calibration (0x3FB000). `Nosdk8266::regionFits()` checks both before every erase and refuses otherwise.

Console commands (`/set chunks flash ...`):
- `test`: ring cache self test on the real window: 400 inserts into 4 sectors (wraps three times), read every survivor back.
- `snap`: copies every live binary half record into flash (one 128 B entry per pool half, entry = half index) and switches `chunkVoxel` / `chunkYMask` / `chunkVertical` / `chunkCoarse` to read them through the window with 32-bit loads. The RAM pool is not freed, so this measures read speed, not RAM saved. A write to a half (take, release, store) drops its mirror bit and it reads RAM again. HDDA and Horizontal Sweep call `chunkBinary()` directly and still read RAM.
- `off`, `status`.

### espemu results (2026-12-25, emulator only, `tools/espemu_flash_cache_bench.py`)
nosdk8266 160 MHz, flash 40 MHz, new Riverlands world, freefly, streaming frozen, 7-8 `[FPS]` samples each:

| renderer | RAM | flash window |
|---|---|---|
| Plane AoS | 167.2 ms (6.00 fps) | 167.8 ms (6.00 fps) |
| Plane SoA | 184.8 ms (5.40 fps) | 185.4 ms (5.40 fps) |
| Vertical Sweep | 66.8 ms (15.00 fps) | 68.4 ms (14.60 fps) |

- Self test: PASS (400 inserts, 288 evicted, 13 sector erases, 112 live, 0 bad words, 0 verify failures). The insert read-back through the window agreed with the programmed data, so espemu's window is coherent after program/erase (the emulator, not the chip).
- Snapshot: 13 sectors, 102 of 404 pool halves were binary records (the rest are full slots or inline slabs); erase ~550 ms, program ~42 ms in the emulator; ~200k accessor reads per 10 s segment came from flash.
- Reading: about +0.4% frame time on Plane AoS and SoA, +2.3% on Vertical Sweep, for the share of chunks that are binary halves. A pool where most halves are mirrored would pay more. espemu models flash refill time; the real cache behaviour on a board is unknown.
- The erase stalls (~tens of ms per sector on a real chip, ~550 ms for 13 sectors here) make `snap` a menu-time action, not something to call per frame.

### Not done
- Freeing the RAM copy (the actual gain), and keeping non-resident chunks in the ring cache (`flash_cache.h`) and loading them back without regeneration.
- Full slots (`SubChunk`, 240 B) and inline slabs are not mirrored.
- Hardware run.
