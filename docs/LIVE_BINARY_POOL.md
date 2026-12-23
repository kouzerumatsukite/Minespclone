# Live binary resident pool (#131)

The original opt-in experiment used the real engine paths with the existing 240 B pair allocator. `/set chunks binary true` permits exact binary records on subsequent loads and edits (for a clean comparison, save/exit and Continue or start a new scratch world). `false` stops new binary allocations; already-live binary records remain readable and can still be edited safely. The setting is runtime-only. Since V64dl, binary, inline and full surface compression default on. For plain packed/extended allocations, disable all three using `/set chunks surface off`, `/set chunks binary false`, and `/set chunks inline false`. Existing residents remain exact; reboot restores defaults.

## Representation and ownership

| Format | Units | Payload |
|---|---:|---:|
| Known air | 0 | 0 B |
| Exact binary (up to two materials, including air) | 1 | 120 B |
| Packed (up to four materials) | 2 | 240 B |
| Extended | 3 | 360 B |

The 120 B record holds 64 B selectors, 22 B pyramid summaries, two full-byte material IDs and 32 B padding. Vertical occupancy is derived from both palette IDs, including two non-air IDs. The current raw voxel codec, generation and R55 save format still support IDs 0–15. A direct byte-palette test covers 200 and 255 in the binary codec, but these IDs are not valid game materials; widening the entire world format is a separate task.

An existing pair handle plus two tag bits per layer distinguishes a whole pair from its low/high binary halves. Tags add 1 B per XZ column (ESP8266) or 2 B including alignment (wide-index hosts/ESP32/WASM). At width 9 this is 81/162 B; width 12 is 144/288 B. Pair-level visibility/physics cooldown is shared conservatively by two binary owners; a touch or recent load of one may protect its sibling too. It does not make siblings share voxel data. This may affect eviction ranking and needs measurement. Cross-frame renderer revisions invalidate both siblings conservatively on a binary write.

The four whole pairs remain reserved during normal streaming; filling a hole in an already split pair is allowed. Promotion publishes a replacement only when it fits. Packed growth can use its own free sibling in place after staging raw voxels; extended growth needs a separate whole pair plus an overflow half. Dirty save failure retains owner and bytes. All-air edits release only the record's own storage and still save the edit. No relocation, cutoffs, sparse exceptions, lossy records, height changes or view policy changes are included.

The Memory view, `/set chunks status` and Render Lab inspector distinguish 120 B units used/capacity and free whole pairs. Render Lab additionally identifies binary, packed and extended residents and reports actual occupied bytes. Existing portable scenes and save files stay unchanged.

## Native streaming and rendering benchmark

Baseline `622d785235d2e19bee296d2cceb44e6107ac755e`, GCC 14, `-O2`, seed 1, width 9/12, height 32, Plane AoS, 128 steps. 150 fixed camera frames with 25 warm-up; move east/west (shift window as needed) and turn 180° at frames 50 and 100. Identical 4 loads/frame and render settings. Compare baseline's actual untagged allocation with new tags charged against the same pool+window budget; floor pool capacity to whole pairs. Guard tables and other fixed allocations at each width are the same; this is not a measurement of all device heap, stack or LittleFS transients.

| Width | Preset | Baseline data/frame | Binary data/frame | Gain | Binary records/frame | p95 stream+render ms, baseline → enabled |
|---:|---|---:|---:|---:|---:|---:|---:|
| 9 | Mountains | 63.62 | 66.21 | +2.59 | 9.14 | 0.134 → 0.198 |
| 9 | Riverlands | 58.36 | 59.70 | +1.34 | 6.03 | 0.247 → 0.375 |
| 9 | Snowlands | 59.34 | 60.50 | +1.16 | 4.92 | 0.085 → 0.086 |
| 12 | Mountains | 177.99 | 189.50 | +11.51 | 31.38 | 0.135 → 0.203 |
| 12 | Riverlands | 159.10 | 162.81 | +3.71 | 18.96 | 0.270 → 0.273 |
| 12 | Snowlands | 150.74 | 154.08 | +3.34 | 15.52 | 0.068 → 0.088 |

Width 9: 76 → 75 pairs; pool+window 19,345 → 19,267 B. Width 12: 212 → 210 pairs; 52,842 → 52,650 B. Across three host repeats resident counts matched, time varied with concurrent host load; table reports median of three run p95s. All six traces gained exact residents; no additional visible reach claim (sampled holes were zero). Host timings are not device FPS.

Reproduce with `g++ -std=gnu++17 -O2 -DBASELINE_BINARY_BENCH -I/path/to/base tools/live_binary_bench.cpp -o /tmp/binary-base -lm` and `g++ -std=gnu++17 -O2 -I. tools/live_binary_bench.cpp -o /tmp/binary-on -lm`. Run each in an isolated scratch directory; the benchmark clears its local saves.

## ESP8266 firmware size

Local Debian GCC 12.2.0 / picolibc 1.8, NoSDK 160 MHz, flash 80 MHz, IRAM tier 3, baseline and PR built with same toolchain.

| Section | Baseline B | New B | Delta B |
|---|---:|---:|---:|
| IRAM | 30,228 | 29,948 | -280 |
| static DRAM | 11,968 | 11,968 | 0 |
| IROM | 368,628 | 370,524 | +1,896 |

Additional per-window tag bytes above are heap allocations, not static DRAM. Physical device validation remains pending.

## ESPemu whole-game check

Owner's espemu head `ee14754b810831c3d0653feea3fe44dc14907279`, actual NoSDK images. The experimental image for this test changes only the runtime bool's initial value to true; the PR retains false. TFT 128×128, 160 MHz CPU/80 MHz flash, default 9×9 Riverlands, Auto pool, identical camera/turn inputs via `tools/espemu_renderer_bench.py --downs=5 --seg=6 --tp=26.5,21,14.5 --yaw=3142 --pitch=-300`. Both initialized 212 pairs and the same final camera position. Each FPS mean uses three UART samples after warm-up per renderer; the world continues streaming, so this is not an isolated codec-speed comparison.

| Renderer | Baseline FPS | Enabled FPS | Baseline / enabled frame ms |
|---|---:|---:|---:|
| HDDA | 6.87 | 6.60 | 145.58 / 151.60 |
| Y-Sweep | 20.20 | 19.60 | 49.44 / 50.92 |
| Plane SoA | 5.17 | 5.10 | 194.49 / 196.31 |
| Plane AoS | 6.20 | 5.93 | 161.76 / 168.47 |

Final data residency 192 → 204 (+12, 6.25%); known air 98 → 102; unloaded 34 → 18; free whole pairs 4 → 9; free heap 9,244 → 9,164 B (the extra 81-byte tag array plus allocator rounding). Enabled uses 406/424 units at the final sample. Binary saves resident space while lookup/tag overhead and different residency can cost frame time; keep disabled by default. No board or real LittleFS heap-low-water result yet.
