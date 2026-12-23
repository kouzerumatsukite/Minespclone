# Power-cut test firmware: pickup notes (paused 2026-12-23, waiting for R55 batching merge)

Goal: nosdk8266 image testing R55 (regionstore dirty-overlay append + compact) and R6E1 (tools/sol_r64_eof.h) on real flash, with an external oracle.

Done so far
- `powercut_platform.h`: platform adapter derived from tools/luna_lfs_platform.h (runtime checked-sync flag per store, `pcDropNextWrite` fault hook).

Design decided (not yet written)
- Oracle = raw ROM flash ring in sectors 0x3F8000/0x3F9000 (below EEPROM 0x3FB000, above LittleFS end 0x3F7FFF), independent of LittleFS. 16-byte CRC records {magic,id,val,crc}; sector header written LAST after a snapshot so a cut during rotation keeps the old sector.
- Edits are a pure function of (store, n). Per edit: write BEGIN(n), call store, on true write ACK(n). After a cut: edits 1..ACK must be present; edit ACK+1 may be old or whole; nothing else may differ. No intent record is needed for correctness; BEGIN/compaction begin/end only classify what was in flight.
- Boot: mount WITHOUT format (production LittleFS.begin() silently formats on mount failure; add `mountOnly()` in the FS.h overlay). Mount failure = FAIL. FAIL is latched in the oracle, LED fast flash, halt; PASS = 3 blinks then work. Serial line per boot with counters.
- First boot (no valid oracle): format FS, mkdir /t0 and /p0, erase+init oracle sectors.
- Planted faults (PC_PLANT): after an acked edit, truncate the store file back to its pre-append size (lost acked edit), pick an edit whose key is not reused soon.
- Emulator: esp-emu-gui `--power-cut N:BYTES --power-cut-stop --flash-out`, chain many cuts, parse UART for PASS/FAIL.
- Build: gcc-xtensa-lx106 13.2 + picolibc via apt (apt-get update first). tools/luna_build_lfs.py fails on this toolchain in luna_r64_device_store.h (uint32_t is long), so use a self-contained source (own lab:: helpers) instead of luna_lfs_bench.cpp; image via tools/builder_server.py elf_to_nosdk_bin. Flash with esptool --flash_mode dio --flash_size 4MB at 0x0 after erase_flash.
- Rebase the R55 side on main after the read-batching PR merges.
