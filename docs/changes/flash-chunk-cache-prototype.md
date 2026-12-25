---
title: Flash chunk cache prototype
summary: Prototype of a FIFO chunk cache in spare flash read through the memory-mapped window (world/flash_cache.h); host test only, not wired into the engine.
---
Adds `firmware/minespclone/src/world/flash_cache.h`, a header-only cache that stores 120-byte half records in reserved flash sectors and reads them back with 32-bit loads through the flash window, like PROGMEM. Nothing includes it yet. Design and open hardware questions: `docs/FLASH_CHUNK_CACHE.md`.

## Validation
- source written: yes
- host tests: `tests/cpp/flash_cache_test.cpp` (mock flash enforcing 1 -> 0 programming, ring wrap-around, eviction, corruption, voxel reads vs `binaryVoxel`), with ASan/UBSan
- native, WASM, firmware compile: not run (header not included anywhere; nosdk backend only syntax-checked on the host)
- hardware: not run
