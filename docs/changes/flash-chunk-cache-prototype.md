---
title: Flash chunk cache prototype
summary: Prototype flash chunk cache read through the memory-mapped window, plus an off-by-default nosdk8266 option (MINESPCLONE_FLASH_CACHE) that reads mirrored chunks from flash; host tests and espemu only.
---
Adds `firmware/minespclone/src/world/flash_cache.h`, a header-only cache that stores 120-byte half records in reserved flash sectors and reads them back with 32-bit loads through the flash window, like PROGMEM. Nothing includes it yet. Design and open hardware questions: `docs/FLASH_CHUNK_CACHE.md`.

`MINESPCLONE_FLASH_CACHE=1` (nosdk8266 only, compile error elsewhere, off by default) adds `world/flash_mirror.h` and `/set chunks flash test|snap|off|status`: a ring-cache self test on the real window, and a snapshot that copies the pool's binary half records into flash after the app image and reads them back through the window in `chunkVoxel`, `chunkYMask`, `chunkVertical` and `chunkCoarse`. The RAM pool is kept, so it measures read speed only. The region starts at the first sector after the app image and is checked to stay inside the 1 MiB window, so it cannot overlap the app or LittleFS. `EXTRA_CXXFLAGS` is now passed through by `build-nosdk.sh`. `tools/espemu_flash_cache_bench.py` runs the A/B.

## Validation
- source written: yes
- host tests: `tests/cpp/flash_cache_test.cpp` (mock flash enforcing 1 -> 0 programming, ring wrap-around, eviction, corruption, voxel reads vs `binaryVoxel`), ASan/UBSan
- firmware compile: nosdk8266 160 MHz builds with the option on (IROM 403,364 B) and off (identical to before: IROM 399,996 B, IRAM 28,648 B, DRAM 12,832 B). Arduino and nonos8266 not built; the option is a compile error there.
- emulator (espemu): self test PASS; Plane AoS 167.2 -> 167.8 ms, SoA 184.8 -> 185.4 ms, Vertical Sweep 66.8 -> 68.4 ms with mirrored chunks read from flash
- hardware: not run
