# Append-only R64 checkpoint candidate for #168

R6E1 is an isolated research format based on the sorted R64 harness at `952e38d9b72668c468bb5bd6b1bb1060e9d7927b`. The original R6T1 comparator is pinned at `68da71c791d580c5fec4c15cf4856ed51d82abff`.

## Recovery contract

- The file begins with an immutable eight-byte format header. Each transaction appends a 12-byte frame header, one existing voxel record, an optional sorted index, and a 20-byte footer. Zero-length voxel records encode explicit air. Every 32 edits, the sorted index lists all current keys and their frame offsets. The footer holds the transaction start, checkpoint start, sequence and a checksum.
- Acknowledgment follows the single successful checked sync and close of the complete append. The normal write path seeks to EOF. Creation and compaction have separate staging and publication steps. No index or locator byte is rewritten at the start of the active file.
- A healthy open validates the EOF footer, loads the named checkpoint and checks transaction checksums while replaying subsequent edits. It reads at most 32 transactions, including the checkpoint. Compaction ends with a checkpoint and publishes a synced replacement through a backup rename.
- A torn append triggers a backward footer search over at most 1,602 bytes, followed by at most 32 transactions of replay. This assumes one in-flight append. Truncation is limited to a suffix shorter than its declared transaction. A full malformed transaction, an invalid checkpoint, impossible offsets, or a tail beyond this recovery rule fails closed. There is no automatic full-file salvage in this candidate.
- The fixed offset array and scratch use `sizeof(Store)` and `sizeof(Scratch)` in the adapter. A second Store is used during compaction. Exact peak heap and stack are open, and padding to the R55 budget has not been attempted.

## Reproduction

```sh
g++ -std=c++17 -O2 tools/sol_r64_eof.cpp -o sol-r64-eof
./sol-r64-eof NEW_EMPTY_DIRECTORY > eof.csv
```

The host fixture tested 287 byte-prefix cuts around ordinary edits and checkpoint publication, 40 compaction failure settings, failed writes and syncs, an invalid footer checksum, explicit air, and unavailable scratch. The reference verifies acknowledged values before a retry and checks all 256 keys in the full benchmark. The host file `R64_EOF/r64e-sample.r6e` is emitted before compaction with an uncheckpointed tail.

For a disposable ESP8266 NoSDK LittleFS sample, set the Xtensa and picolibc paths as in Luna’s #156 instructions. Use a fresh build directory.

```powershell
python tools/luna_build_lfs.py XTENSA_BIN PICOLIBC_ROOT build/eof-image tools/sol_r64_eof_lfs.cpp
python tools/sol_run_eof_image.py ESPEMU XTENSA_NM build/eof-image
```

The local sample ran with Luna’s patched headless emulator and instantaneous flash. Both boots verified 128 saved and 128 absent keys, including an explicit-air edit, with 17 transactions of replay. The sample-only LittleFS adapter checks both sync and close return values. The image is disposable and for emulation. The pinned ESPemu #75 off/on performance comparison, emulated byte-prefix power cuts and physical flash are separate work.

## Initial host measurements

On Luna’s 4,096 interleaved Hills edits, sorted R64 wrote 300,612 logical bytes and R6E1 wrote 513,428 B. Both issued exactly 4,096 file syncs. At the end of the log, sorted R64 averaged 8,450 file reads per cold key versus six for R6E1. These measurement stops are multiples of the checkpoint interval and exercise the favorable case with no uncheckpointed edits. The host interruption tests and the 17-transaction emulator sample cover otherwise different points in the replay window. See the [raw host CSV](benchmarks/sol_r64_eof.csv). This comparison does not measure LittleFS block traffic.
