# Inline 8-bit cutoff survey

Host experiment following [the proposal](https://github.com/kouzerumatsukite/Minespclone/pull/122) and the [lossless cutoff design](ENGINE_EXPERIMENTS_DRAFT.md#lossless-cutoff-storage). Firmware, saves and settings are unchanged.

## Method

Run the existing R0 route for all nine terrain presets, seeds 1 and 42, at 9×9 with 76 pairs and 12×12 with 212 pairs. Classify exact resident voxel contents after edits, including air, caves and overhangs. Counts are resident-subchunk samples across frames. Known air is counted separately. The source residency trace stays fixed for every candidate. The baseline commit is `a96a298a3f51da809e85d6ea756870598b57c56e`.

A host model allocates 60 B quarters within 240 B pairs, retaining four free pairs for edits. A packed base requires a whole pair and an extended record requires another half. Replacement allocation precedes release. Metadata is charged against the same fixed budget, rounding usable capacity down to whole pairs. The model charges a packed nibble per pair for quarter bookkeeping. Existing residency metadata is common to all options. These are modeled allocations, with no feedback from failed allocations into the source world. Missing samples are repeated frame observations of failed allocations, not visible fog duration or hardware frame times.

## Encodings

- Spare heights use codes starting at the original pair count, with 255 reserved. For 15 materials and eight heights, all codes fit only up to 135 pairs. Solid-only codes fit up to 240 pairs. The survey uses the original pair count for these tests.
- Direct 4+4 stores material 1…15 and height 1…8. Direct 5+3 stores material 1…31 and height minus one. A separate tag distinguishes inline bytes from references, including 0xFF. Height zero uses the existing empty state.
- Palette 5+3 maps 32 indices to material IDs using 32 B of shared storage. The survey uses an identity palette for IDs 1…32. A remapping policy and lifetime would need design before deployment.
- Two-bit tags use 00 for a packed or extended base, 01 and 10 for the two binary halves, and 11 for inline. Extended overflow is distinguished in the base. Three-bit tags add the 60 B column record using the wide tag meanings. Binary/column-only variants omit inline encoding. The 16-bit reference variant charges another byte per window entry and supports up to 8,192 pairs with seven reference tags. It also uses the column option.
- Column records hold 64 four-bit heights, one material and the existing summaries. Exact matches require one material below air in every column. Mixed materials, holes and overhangs fall back to ordinary storage.

## Metadata at larger windows

For four vertical entries per column, the following costs include the index and tag table, excluding common residency and dirty metadata, palette and allocator bookkeeping.

| Window | Index only | 2-bit tags | 3-bit tags | Wide |
| --- | ---: | ---: | ---: | ---: |
| 9×9 | 324 B | 405 B | 446 B | 648 B |
| 12×12 | 576 B | 720 B | 792 B | 1,152 B |
| 33×33 | 4,356 B | 5,445 B | 5,990 B | 8,712 B |
| 63×63 | 15,876 B | 19,845 B | 21,830 B | 31,752 B |

## Results

Units are 120 B. Ideal counts requested payload; net counts allocated payload plus modeled metadata, normalized per 100 resident-data samples. Peak is live payload plus metadata shown separately. Missing counts failed samples, and promotions count successful growth of existing records. A lower net value can also reflect missing data, so read it with the failure counts.

### 9×9

| Layout | Pairs | Metadata B | Ideal units/100 | Net units/100 | Peak payload B | Missing | Promotions |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| current | 76 | 0 | 222.578 | 222.340 | 17280 | 684 | 0 |
| spare heights | 76 | 0 | 197.426 | 197.236 | 17280 | 459 | 11 |
| spare solids | 76 | 0 | 221.386 | 221.151 | 17280 | 669 | 2 |
| binary 2-bit | 75 | 81 | 195.634 | 196.279 | 17040 | 710 | 31 |
| column 3-bit | 75 | 160 | 184.671 | 186.369 | 16980 | 704 | 31 |
| 4+4 2-bit | 75 | 81 | 183.058 | 183.703 | 17040 | 710 | 33 |
| 5+3 2-bit | 75 | 81 | 183.058 | 183.703 | 17040 | 710 | 33 |
| palette 2-bit | 75 | 113 | 183.058 | 184.128 | 17040 | 710 | 33 |
| 4+4 3-bit | 75 | 160 | 178.383 | 180.081 | 16980 | 704 | 33 |
| 5+3 3-bit | 75 | 160 | 178.383 | 180.081 | 16980 | 704 | 33 |
| palette 3-bit | 75 | 192 | 178.383 | 180.506 | 16980 | 704 | 33 |
| wide 16-bit | 74 | 361 | 178.383 | 182.250 | 16800 | 1510 | 31 |

### 12×12

| Layout | Pairs | Metadata B | Ideal units/100 | Net units/100 | Peak payload B | Missing | Promotions |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| current | 212 | 0 | 224.102 | 224.005 | 49920 | 774 | 0 |
| spare heights | 212 | 0 | 219.479 | 219.402 | 49920 | 546 | 9 |
| spare solids | 212 | 0 | 223.343 | 223.248 | 49920 | 762 | 2 |
| binary 2-bit | 211 | 144 | 199.271 | 199.986 | 49680 | 14 | 41 |
| column 3-bit | 210 | 321 | 188.995 | 190.455 | 49440 | 586 | 41 |
| 4+4 2-bit | 211 | 144 | 187.549 | 188.264 | 49680 | 14 | 43 |
| 5+3 2-bit | 211 | 144 | 187.549 | 188.264 | 49680 | 14 | 43 |
| palette 2-bit | 211 | 176 | 187.549 | 188.423 | 49680 | 14 | 43 |
| 4+4 3-bit | 210 | 321 | 183.134 | 184.594 | 49440 | 586 | 43 |
| 5+3 3-bit | 210 | 321 | 183.134 | 184.594 | 49440 | 586 | 43 |
| palette 3-bit | 210 | 353 | 183.134 | 184.754 | 49440 | 586 | 43 |
| wide 16-bit | 209 | 681 | 183.134 | 186.249 | 49200 | 1172 | 43 |

The 12×12 trace contains 318,919 exact binary candidates. Of these, 4,872 are uniform solids (1.528%), 145,675 are partial slabs (45.678%) and 113,403 are column-only cutoffs (35.559%). The 9×9 coverage is 2.214%, 44.461% and 34.699% respectively. All sampled inline materials fit four bits, so 4+4 and 5+3 have identical eligibility. The palette adds overhead on these traces.

## Host timings

A single MSYS2 GCC 16.2.0 -O2 Windows run gave packed voxel lookup 3.69 ns/op, 4+4 1.74, 5+3 1.22, palette 2.29, wide 1.83 and column 3.38. Cutoff encoding took 0.81 ns for both direct layouts and 7.00 ns for palette search. Classification plus column encoding took 1,358 ns/op. A single-voxel dig followed by packed rebuilding took 5,092 ns from packed data and 3,634 ns from an inline slab. These synthetic host loops include materialization and rebuilding for the dig, excluding allocation and persistence. Timings vary between runs and do not predict ESP8266 performance.

## Recommendation

Start a device prototype with direct 5+3 and two-bit tags. It matches 4+4 on these traces and leaves room for additional material IDs at the same per-entry cost. The 12×12 modeled net falls from 224.005 to 188.264 units/100. Three-bit tags with independently allocated columns reach 184.594, with more metadata and a different failure pattern. Test column allocation, edit promotion and streaming together before adopting it. Keep the palette as an option if future block IDs exceed 31. The wide variant buys index range and costs an extra byte per entry.

The spare-code scheme is cheap for small pools, but loses coverage as the pool grows. Any resize must re-encode references safely. For tagged designs, keep residency and dirty state independent, and validate the tag before accessing or releasing a pool slot. On promotion, allocate and encode the replacement before publishing it. Preserve old data and defer the edit on failure.

## Reproduction and limits

Build from the repository root with `g++ -std=gnu++17 -O2 tests/cpp/subchunk_kinds_survey.cpp -o subchunk_kinds_survey -lm`. Run `inline8-check`, `inline8` and `inline8-bench` on the executable. The first two create or clear `./saves`, so use a fresh scratch directory. Results go to stderr and engine chatter to stdout. The survey prints per-preset material counts, ideal and actual units, peak, metadata, attempts, promotions and refusal reasons.

Checks cover code widths, sentinel collisions, all material/height combinations, 512-voxel column round trips, invalid records, holes, mixed materials, allocation failure and a saved tunnel readback. The 60 B column encoder uses a temporary record and the existing packed input; a device conversion also needs scratch space and a safe publication protocol. The repository UI and C++ runners stopped on log-limit and flash-full filesystem checks on Windows. Both failures also reproduce on the untouched baseline. The host survey has no firmware or board measurements. See the [standalone ESP8266 benchmark](ESP8266_CUTOFF_BENCH.md) for emulated results. The model does not implement the proposed tagged references in the engine or measure real allocator fragmentation, total heap overhead, ray parity, or worst-frame latency.
