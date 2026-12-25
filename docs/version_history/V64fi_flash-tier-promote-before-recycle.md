# V64fi — Flash tier saves live chunks before a sector is recycled

**Timestamp:** 2026-12-25 16:28 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Follow-up to the flash tier (`world/flash_tier.h`, nosdk8266 only, option off by default). When the FIFO ring returns to a sector, each entry still in use is promoted back into the RAM pool (while 24 pool halves stay free), else held in RAM across the erase and reprogrammed into the first entries of the fresh sector (up to 8, no extra erase), else its chunk is unloaded as before. Tunables: `MINESPCLONE_FLASH_TIER_RECYCLE`, `_PROMOTE_FREE_HALVES`, `_FORWARD_MAX`. New console command `/set chunks flash check` verifies every flash-resident chunk against its entry. Details and numbers: `docs/FLASH_CHUNK_CACHE.md`.

## Validation
- source written: yes
- host tests: `tests/cpp/run.sh`, `tests/ui/run.sh` (option off, unchanged behaviour)
- firmware compile: nosdk8266 160 MHz with the option on (default recycle, and forward-only variant); option off built before and after
- emulator (espemu), same 60 s flight: early unloads 174 -> 0, erases about 17 -> 11 per minute, frame time 65.2 -> 62.6 ms; forward path alone: 102 forwarded, 79 unloaded, `check` ok
- hardware: not run
