---
title: Flash tier saves live chunks before a sector is recycled
summary: With MINESPCLONE_FLASH_CACHE (off by default), a flash sector about to be erased first promotes its still-needed chunks back to the RAM pool, or forwards a few across the erase, instead of unloading them; early unloads 174 -> 0 in the espemu flight. Host tests and espemu only.
---
Follow-up to the flash tier (`world/flash_tier.h`, nosdk8266 only, option off by default). When the FIFO ring returns to a sector, each entry still in use is promoted back into the RAM pool (while 24 pool halves stay free), else held in RAM across the erase and reprogrammed into the first entries of the fresh sector (up to 8, no extra erase), else its chunk is unloaded as before. Tunables: `MINESPCLONE_FLASH_TIER_RECYCLE`, `_PROMOTE_FREE_HALVES`, `_FORWARD_MAX`. New console command `/set chunks flash check` verifies every flash-resident chunk against its entry. Details and numbers: `docs/FLASH_CHUNK_CACHE.md`.

## Validation
- source written: yes
- host tests: `tests/cpp/run.sh`, `tests/ui/run.sh` (option off, unchanged behaviour)
- firmware compile: nosdk8266 160 MHz with the option on (default recycle, and forward-only variant); option off built before and after
- emulator (espemu), same 60 s flight: early unloads 174 -> 0, erases about 17 -> 11 per minute, frame time 65.2 -> 62.6 ms; forward path alone: 102 forwarded, 79 unloaded, `check` ok
- hardware: not run
