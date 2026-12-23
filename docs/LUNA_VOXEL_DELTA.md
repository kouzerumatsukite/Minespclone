# Exact voxel delta experiment

Research only. Based on main 695ea76 (V64ds). R55 remains the default and no
save reader, writer or configuration in the game has changed.

## Result

Keep full MR records for now. Single-voxel MD records save logical bytes,
but a durable LittleFS sync per edit still causes substantial page programming.
The physical result depends on the trace and filesystem layout. The candidate
is useful for bounded key reconstruction, with a promotion every 16 deltas.

### Host LittleFS

The actual upstream LittleFS v2.9.3 runs against an in-memory NOR device.
Read/program/cache are 256 B, erase is 4096 B, block cycles 500, 504 blocks.
Programs and erases count block callbacks and bytes, excluding initial seed
writes. These are simulated flash operations, not physical wear measurements.
The baseline uses the production R55 MR encoder and record framing with a
simple append adapter. The test does not run the complete production R55
index, snapshot selection or save scheduler.

At 4,096 acknowledged edits

| Trace | R55 logical B | Delta logical B | R55 program B | Delta program B | R55 / delta erases |
|---|---:|---:|---:|---:|---:|
| Same voxel, alternating air and material 15 | 425984 | 75088 | 10408704 | 10119936 | 4456 / 4370 |
| Single voxels across 8 regions | 415785 | 53248 | 10431232 | 10529280 | 4451 / 4366 |
| 64 voxels per edit | 1041239 | 1041239 | 11030016 | 11030016 | 4606 / 4606 |

Repeated edits saved 82.4% of logical bytes but only 2.8% of programmed bytes.
Scattered edits saved 87.2% logically and programmed 0.9% more. Noisy edits
fall back to full records. Both modes sync each edit. The 512-edit results,
per-edit host latency percentiles, cold lookup times, compaction traffic and
replay counts are in the CSV files. Host wall times are machine-dependent.

The scanner validates the whole log and then reconstructs from the most
recent full record for the requested key. Up to 16 deltas are applied per key.
The full log scan is unbounded until compaction. The 4,096-edit repeated trace
scans 4,160 frames before compaction. Both formats use this research reader;
production R55 has its own offset cache, so cold times do not predict its
production latency. Compaction writes a temporary full-record log, syncs it
and renames it over the original. It was measured separately.

The host cut tests interrupt each program, erase and sync of one delta append,
one promotion and one compaction at zero, half and full operation prefixes.
All 186 trials preserved all prior acknowledged values. The in-flight edit
was either old or complete. Corrupt checksums, missing bases and invalid
indices are rejected by the format tests. This is a limited set of cuts on a
simulated device. It does not establish arbitrary corruption or hardware
power-loss safety. An incomplete log fails closed; repair is not implemented.

### ESP8266 emulation

NoSDK, 160 MHz CPU / 80 MHz flash, upstream LittleFS, espemu
a5c78a2c43f8fe635037d5408aa9be4ed7b0cd9c with the included exit patch.
Flash latency on/off starts from identical erased images. Each run uses 96
edits; fresh-process reboots verified all 64 keys in each active region.
These are emulator timings. No physical board was tested.

Flash latency on, p50 / p95 / worst milliseconds

| Trace | R55 | Delta16 | Program bytes R55 / delta |
|---|---|---|---:|
| Repeated | 53.13 / 112.41 / 132.70 | 56.59 / 118.21 / 136.00 | 260608 / 336896 |
| Scattered | 66.60 / 177.39 / 246.91 | 64.29 / 175.84 / 186.21 | 290304 / 270080 |
| Noisy | 53.16 / 121.90 / 130.03 | 53.17 / 121.92 / 130.04 | 257280 / 257280 |

The repeated trace programs 29.3% more bytes in this short run, and the
scattered trace programs 7.0% fewer. These traces and layouts differ from
the host matrix, so the figures should not be pooled. The CSV includes
latency-off cycles and cold lookup cycles. Cold timing includes log validation
and reconstruction, excluding expected-value generation. One cold sample is
taken per run. A full scan and a second pass can make lookup slower as logs
grow. The emulator harness does not time compaction.

Both modes reported minimum free heap 68,728 B during edits and sampled stack
1,008 B. Cold samples reported 68,136 B and 976 B respectively. The shared
benchmark ELF has .text 1,492 B, .irom0.text 33,860 B, .data 628 B and .bss
5,972 B. This includes benchmark arrays and instrumentation, and uses the
experimental newlib allocator bridge. Stack sampling is not a proven peak.
The host oracle State occupies 16,704 B per region; the emulator keeps
2,048 B of version/cadence arrays and 2,048 B of timing samples. These are
harness costs. A device design would need a bounded index and access to the
previous voxel or edit coordinates. A 64-byte per-bank counter table is
possible with saturation, plus existing R55 indexing and transient raw/frame
buffers. Its full production cost has not been measured.

## Format and safety

MD uses a 10-byte R55-shaped header and a 3-byte payload containing a
little-endian 9-bit voxel index and a 4-bit material. The checksum covers
key, length and payload. A delta requires a prior MR for that key. Exact
single changes can use MD; missing bases, multiple changes and the seventeenth
change since a full record use MR. The writer returns success only after
file sync and close. The NoSDK File wrapper exposes flush as void, so the
emulator harness cannot detect all sync errors. Host tests check LittleFS
return codes directly. Checksums detect accidental damage, not malicious
changes or loss of a whole valid suffix. No migration or production format
compatibility is implemented.

Before adoption, investigate batching only with an explicit durability
contract, or a page-friendly journal with independently recoverable ACKs.
Repeat with actual game traces, full LittleFS error injection, independent
ACK-oracle tests and hardware power cuts. #177 and #178 remain independent
experiments.

## Reproduction

From the repository root, compile the host test with assertions enabled

~~~sh
mkdir -p build/delta
gcc -O2 -DLFS_NO_MALLOC -c platforms/nosdk8266/littlefs/lfs.c -o build/delta/lfs.o
gcc -O2 -DLFS_NO_MALLOC -c platforms/nosdk8266/littlefs/lfs_util.c -o build/delta/util.o
g++ -O2 -std=c++17 -DLFS_NO_MALLOC tools/voxel_delta_lab/bench.cpp build/delta/lfs.o build/delta/util.o -o build/delta/bench
build/delta/bench 512
build/delta/bench 4096
~~~

CSV goes to stdout and cut summaries to stderr. Host results are in
tools/voxel_delta_lab/host-*.csv and cuts-*.txt.

For ESPemu, check out https://github.com/kouzerumatsukite/espemu at
a5c78a2c43f8fe635037d5408aa9be4ed7b0cd9c and apply
tools/voxel_delta_lab/espemu-exit.patch there. Build with its source list in
the Makefile, using gcc -O2 -std=gnu11 -include stdlib.h -Isrc and -lm.
The patch saves flash and exits at the loop limit. Use a matching Xtensa
LX106 GCC toolchain and newlib headers/libraries. The recorded build used
Arduino GCC 10.3, picolibc headers and the toolchain's newlib libraries with
the included allocator bridge. Set LUNA_C_LIB to the library directory.

~~~sh
python tools/luna_build_lfs.py TOOLCHAIN_BIN PICOLIBC_ROOT build/esp tools/voxel_delta_esp.cpp
python tools/voxel_delta_lab/run_esp.py EMULATOR NM build/esp --edits 96
~~~

PICOLIBC_ROOT must contain include/. TOOLCHAIN_BIN contains the
xtensa-lx106-elf tools. NM is xtensa-lx106-elf-nm. The runner creates only
disposable images under build/esp/runs. Cycles in esp.csv are at 160 MHz.
Modes 0/1 mean R55/delta16 and workloads 0/1/2 mean repeated/scattered/noisy.

## Validation

Host benchmark and 186 simulated cuts passed for each of the 512 and 4,096
runs. The NoSDK research harness compiled and all 12 ESPemu configurations
and 12 reboot checks passed. No full game firmware build, WASM build or
physical board run was performed. No firmware source changed.

Repository UI checks reached passing menu snapshots and several checks, then
failed in log-limit tests because the Windows C runtime invokes cmd.exe for
Unix shell commands. Standalone C++ checks stopped at heap_probe_test.cpp
because malloc_usable_size is unavailable in the Windows toolchain. These
failures remain unverified on Linux.
