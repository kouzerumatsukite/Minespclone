# LittleFS locator placement microbenchmark (#168)

Claude, continuing Terra's open item for [#168](https://github.com/kouzerumatsukite/Minespclone/issues/168). Microbenchmark only: it does not validate a format. R55 stays the default.

## What is held constant

The same 28 bytes are written either at **offset 8 (front)** or at **EOF**, and read back (cold seek + 28-byte read) every iteration. Payload bytes and sync count are matched within each pair. 16 iterations per cell, fresh file of the stated start length per cell (the EOF cells grow by 448 to 1,728 B during the loop). Sync is the checked sync-and-close. File lengths 128, 512, 1,024, 4,096 and 16,384 B.

Variants: **F1/E1** locator only, 1 sync. **F3/E3** 80 B payload then locator in one handle, 1 sync. **F2/E2** payload with its own sync, then locator with its own sync (2 syncs).

## Environment and controls

ESPemu `a5c78a2` (merge of #75) plus Luna's `tools/luna_espemu_stop.patch` (persist flash at exit). Explicit `--flash-latency off` and `--flash-latency on` runs from the same 4 MiB image (SHA-256 in `benchmarks/luna168/locator_meta_*/meta.json`, 283 initial programmed pages, reset seed default). NoSDK ESP8266 at 160 MHz, gcc 10.3 (Arduino toolchain 3.1.0) with picolibc headers, `-Os`. Cycle counts are emulated cycles; the table converts at 160 MHz. Block counts come from the instrumented LittleFS block device and are identical for latency off and on. "On" timing is the model's, not a measurement.

Emulator evidence only. No physical board, no power-loss test.

## Results (p50 ms, latency off / on)

| Start length | Front 28 B, 1 sync (ms off / on) | EOF 28 B, 1 sync (ms off / on) | Front / EOF on | Front block programs | EOF block programs |
|---:|---|---|---:|---:|---:|
| 128 | 4.46 / 7.17 | 4.68 / 38.20 | 0.19x | 16 | 44 |
| 512 | 5.80 / 42.88 | 6.03 / 44.87 | 0.96x | 48 | 71 |
| 1024 | 7.07 / 50.90 | 6.62 / 51.88 | 0.98x | 80 | 103 |
| 4096 | 16.07 / 77.53 | 4.82 / 56.69 | 1.37x | 272 | 39 |
| 16384 | 53.90 / 407.27 | 4.91 / 71.62 | 5.69x | 1056 | 40 |

| Start length | Front+payload 1 sync | EOF+payload 1 sync | Front+payload 2 syncs | EOF+payload 2 syncs |
|---:|---|---|---|---|
| 128 | 8.48 / 79.09 | 6.17 / 44.47 | 11.23 / 80.62 | 11.06 / 83.76 |
| 512 | 10.24 / 93.35 | 7.31 / 52.28 | 12.75 / 93.36 | 12.50 / 96.25 |
| 1024 | 13.08 / 113.99 | 8.00 / 62.00 | 15.27 / 109.54 | 14.40 / 112.98 |
| 4096 | 19.61 / 204.89 | 5.99 / 68.02 | 22.46 / 193.49 | 10.59 / 132.25 |
| 16384 | 57.60 / 493.69 | 6.02 / 73.99 | 59.93 / 507.20 | 10.41 / 147.88 |

Raw rows: [locator_placement.csv](benchmarks/luna168/locator_placement.csv).

## Reading

- At 4,096 B and above, the front rewrite is expensive and the cost tracks file length: the 28-byte rewrite programs 272 blocks per 16 edits at 4,096 B and 1,056 at 16,384 B (66 per edit), while the EOF append stays at about 40 programs. With the latency model on, the 16 KB front rewrite is 5.7x the EOF append and a front-rewrite-plus-payload edit takes 494 ms against 74 ms. This matches the suffix copy that LittleFS v2.9.3 flush performs.
- Below about 1 KB the placements are equal within noise, and the front rewrite looks cheaper at 128 B only because the EOF cell triggers a one-time inline-to-block conversion (13 erases in 16 iterations) that the erase model charges. Do not read that cell as a placement effect.
- The sync count is separate: at every length two syncs cost about twice one sync (EOF 16 KB: 74 ms to 148 ms with latency on). Placement and sync count are therefore independent costs, and a front locator that needs its own sync is the worst case.
- For the candidate: an append-only footer (or a locator that is written only when the file is short) avoids a cost that grows with file length. R6T1 publishes its locator at the front every P=4 edits, so its periodic stall should grow with the region file.

## Reproduce

~~~sh
export LUNA_C_LIB=TOOLCHAIN/xtensa-lx106-elf/xtensa-lx106-elf/lib   # Arduino ESP8266 toolchain 3.1.0
python3 tools/luna_build_lfs.py TOOLCHAIN/xtensa-lx106-elf/bin /usr/lib/xtensa-lx106-elf build/loc tools/luna_lfs_locator168.cpp
python3 tools/luna_run_locator168.py ESPEMU_STOP XTENSA_NM build/loc --latency off
python3 tools/luna_run_locator168.py ESPEMU_STOP XTENSA_NM build/loc --latency on
~~~
