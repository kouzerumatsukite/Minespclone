# Tall-world banked R55: NoSDK LittleFS power-cut validation

CutieDot, 2026-12-23 10:38 WITA (UTC+08:00), #140 / #159. Isolated ESP8266 NoSDK test images only; no board or personal flash image was touched. Original pinned draft `886d413eac1c9755f00d9279acde1810ce18e850`; integrated current main V64dl `f2d155c587195875836f9ed9fb4bc927f7dcaf4c`, resolving the one `chunkWriteBinary` conflict with the bank-aware `chunkSlot` accessor and keeping ordinary binary, inline and full surface defaults. No R64 changes.

## Probe design

Use real LittleFS and normal save, metadata publication, compaction and Continue paths. A 64- or 128-block disposable fresh world contains distinct preserved marker voxels across every valid 32-block boundary, plus two exactly known subchunks across Y31/32 or Y63/64. The lower subchunk gains a glass voxel; the upper loses its sole solid voxel and becomes an explicit saved air record. Seed saved and verified before modification. Change player Y by four blocks to distinguish old/new metadata. The mutation run records each successful verified record acknowledgement before further mutations. The verifier is a new emulator process on the saved pre-recovery image, with no in-memory state from the cut. It checks height, seed, old/new position, every bit of both 256 B raw subchunk records, loaded target voxels, and the pre-existing bank markers. Unacknowledged edits may be old or new (not a mixed/torn record), acknowledged records must be new; after metadata publication and into compaction both records and new pose must persist.

The test-only trace patch records the actual accepted mutation ordinal, address, length, operation type, firmware phase and acknowledged mask in espemu, at the same point used by the existing `--power-cut` injector. This is passive observation, not a new fault model. Count includes boot operations. Cases use `--power-cut N:BYTES --power-cut-stop`, before (0), midpoint (n/2) and complete (n) prefixes; the cut event and trace are matched exactly before recovery. The outside-LittleFS canary compares against the clean mutation control because firmware startup legitimately rewrites the EEPROM config sector; the clean boot writes the same bytes there. Firmware/OTA and EEPROM/remaining flash were identical to clean control at each cut. No deliberate edits were made outside the disposable FS/normal boot configuration.

## Results

ESPemu `9cf63f4` + passive trace patch, explicit `--flash-latency off`, GCC 13.3.0, picolibc 1.8.10, 160 MHz CPU, 80 MHz flash. These are deterministic byte-prefix NOR faults, not analog power loss or measured board latencies. The current merged-build probe links IRAM 28,608 B / 32,768 B, DRAM static 12,792 B. Normal app boot, no Wi-Fi or filesystem substitutions. Test checks are independent of flash emulation timing; a physical power interruption still remains outstanding. The apparent boot stall in the initial harness was buffered UART output, resolved by explicitly draining UART before waiting for the mode byte.

| Height | Dirty append | Metadata | Compaction | Total |
|---|---:|---:|---:|---:|
| 64 | 9 | 6 | 9 | **24/24** |
| 128 | 12 | 6 | 9 | **27/27** |
| Total | 21 | 12 | 18 | **51/51** |

All selected cases passed independent cold Continue and exact acknowledged-data checks on the current integrated build, with a clean mutation/reboot control for each height. A separate 51-case matrix passed on the original draft; no doubling up as different test coverage. Explicit-air deletions survived when acknowledged, including cuts while another record was pending, and compaction preserved acknowledged records. No new claims about all possible flash mutations, crash consistency of every possible sequence, every unrelated voxel, or physical power cuts. This is a bounded sample; full hardware ESP8266/ESP32 tests and physical low-heap/stack checks remain separate gates.

- [64 case rows](benchmarks/tall_powercut_64.csv) / [mutation control trace](benchmarks/tall_powercut_trace_64.csv)
- [128 case rows](benchmarks/tall_powercut_128.csv) / [mutation control trace](benchmarks/tall_powercut_trace_128.csv)

`phase`: 1 dirty flush, 2 metadata publication, 3 compaction. `ack` bit 0 lower record, bit 1 upper explicit-air record. `low`, `high`, `pose`: 0 old, 1 new. `cut_matched` verifies the exact requested ordinal/address/size/prefix. `pass` includes outside-FS comparison against the clean control, mode-appropriate metadata and record verification; no personal data or flash images stored.

## Reproduce (test-only, scratch clones)

```sh
# Build a disposable emulator with the passive trace patch at espemu 9cf63f4.
# Apply in a separate espemu checkout, not production.
git -C /path/to/espemu apply /path/to/Minespclone/tools/espemu-tall-powercut-trace.patch
make -C /path/to/espemu -j4 build/esp8266emu
# From Minespclone, normal NoSDK toolchain environment:
OUT_DIR=/tmp/tall-probe bash tools/tall_powercut_build.sh
python3 tools/tall_powercut_run.py /path/to/espemu/build/esp8266emu /tmp/tall-probe /tmp/cuts64 64 full
python3 tools/tall_powercut_run.py /path/to/espemu/build/esp8266emu /tmp/tall-probe /tmp/cuts128 128 full
```

Never point this at personal flash. The runner uses the test image only and creates fresh output directories; stop snapshots are not booted automatically, recovery is in a distinct process. The scratch build instruments acknowledgements and save phase transitions only. In addition, `world_height_test.cpp` checks the bank-aware surface/sparse slot in an upper layer; native narrow and wide and actual WASM height/cache/storage tests cover renderer correctness separately.
