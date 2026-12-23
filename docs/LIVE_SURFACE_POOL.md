# Live exact surface records (#144)

CutieDot, 2026-12-22 15:48 WITA (UTC+08:00). Draft experiment from main V64cx,
`1ffbe7d13343e923faacc2d46e7e7af6e72eaed1`. Independent of the world-height,
R64 and visibility approximation experiments. **Initially disabled by default; VNEXT enables full surface, binary and inline by default.**

## Representation and policy

The existing half-slot tag selects the same 120-byte record as #132. Its
previously unused bytes now carry the codec; no extra per-column metadata,
pool owner, heap buffer or save format. The live engine retains its existing
column-major selector and summary layout (rather than changing the plain
binary layout to match the host prototype).

| Byte(s) | Ordinary | Surface |
|---|---|---|
| 0–63 | column-major selectors | exact occupancy masks |
| 64–85 | existing 22 B hierarchy summaries | same |
| 86–87 | two material bytes | two solid material bytes |
| 88–95 | exception list | 64 top-material flags |
| 96–118 | exception list | exception list |
| 119 | mode/count (low three bits available for data) | mode/count (last entry can share low three bits) |

Overrides are sorted 17-bit entries: 9-bit voxel index (Y/Z/X) and 8-bit
material. RAM and R55 currently support material IDs 0–15; palette and entry
fields do not widen the save codec. Ordinary records include air in the
palette when present, and all exceptions replace a solid default with another
solid. Surface has true column occupancy; holes and overhangs are not filled.
Only the highest occupied voxel may use the second material by default. Buried
grass under a tree remains an exact exception when necessary. The occupancy
summaries are rebuilt from authoritative raw voxels, never inferred from
neighbours.

Known air and enabled inline slabs come first; exact plain binary comes before
the new candidates. Minimize exceptions, ordinary wins ties. Ordinary cap 14,
surface cap 11; smaller experimental caps limit both. With no exceptions, skip
the search. Lists of 1–3 use an early-exit scan; larger lists use binary search.
Classification uses 32 B material counts and 16 B top counts, not a 512-byte
expanded array. Once classified, encoding has no allocation/failure point:
existing half records can be rewritten from their immutable staged raw data;
for a promotion with an occupied sibling, allocate the replacement before
releasing the old record. Packed growth may claim its own free sibling.
Extended growth requires a full pair plus overflow half. The four-whole-pair
streaming reserve is unchanged; actual edits can spend it, as before.
R55 save/unpack/restore is the same exact raw representation. Mode is local to
each record, so disabling the setting cannot invalidate existing residents.

## Try it

In the firmware or Render Lab console:

```
/set chunks binary true
/set chunks inline true
/set chunks surface 0
/set chunks surface 3
/set chunks surface full
/set chunks surface off
/set chunks status
```

Use one surface cap at a time; reload/new world to apply it to existing
residency. Surface mode also permits ordinary binary records when the separate
binary switch is off. To restore packed/extended-only allocation, set surface off, binary false and inline false. `off` affects future allocations/edits, not reads.
`true` is an alias for `full`; `false` for `off`. The Chunk Inspector counts
all one-unit records under its existing binary count; status prints the
surface count and number of records with exceptions (overlapping categories).
No settings file change, no automatic reclassification or approximation.

## Native, real streaming

[Raw CSV](benchmarks/live_surface144_host.csv). Actual engine with narrow pool
index layout, Plane AoS 16 lanes, Fog, 128 steps, View ordering and all load
guards. Mountains/Riverlands/Snowlands, seeds 1/42, 9/12-column windows. Each
route: 150 frames, 25 warm, 4 stream acquisitions/frame, move forward/back,
two turns. 48 runs, 6,000 measured frames. The hit count is a real Plane
renderer hit event (after transparent glass rejection), not a stepped model
or a distance proxy. Timings include streaming and rendering on the host.

Fixed variable allocation budget: 19,625 B (9) or 52,786 B (12). Baseline
75/210 pairs, opt-in 74/209 pairs to charge a conservative extra 240 B for
codec call-stack scratch. This includes actual allocated pool, window
862/1530 B, load guards 187/280 B and 576 B native Plane AoS lane storage.
Other unchanged allocations/static/stack/filesystem costs are common to the
comparison; host heap reporting is not hardware heap measurement.

| Width | Cap | Mean data residents | Mean free pairs | Mean holes/frame | Mean terrain hits | Mean run p95 ms | Worst observed ms |
|---|---|---:|---:|---:|---:|---:|---:|
| 9 | off | 72.72 | 4.36 | 200.30 | 10052.00 | 3.52 | 8.77 |
| 9 | 0 | 75.96 | 4.41 | 195.46 | 10054.71 | 3.79 | 10.60 |
| 9 | 3 | 77.96 | 4.38 | 191.31 | 10054.56 | 3.81 | 12.03 |
| 9 | full | 80.10 | 4.41 | 185.75 | 10057.03 | 3.62 | 10.74 |
| 12 | off | 177.20 | 31.74 | 68.45 | 10580.91 | 3.51 | 10.79 |
| 12 | 0 | 184.00 | 35.20 | 63.53 | 10582.88 | 3.50 | 8.67 |
| 12 | 3 | 187.02 | 36.80 | 58.36 | 10584.39 | 3.62 | 8.06 |
| 12 | full | 190.51 | 38.97 | 54.72 | 10585.23 | 3.95 | 16.06 |

These are averages over six runs per row, with maximum of per-run worst
times. Not pooled p95 or a claim about physical ESP8266 tails. Real default
streaming differs from Terra's shadow policy/route: the gain is 7.39/13.30
data residents at 9/12 for full cap after scratch charge, with little change
in useful rendered hits. Timing is noisy; the worst full-cap 12-column
sample was 16.06 ms. No claim of farther viewing distance.

## ESP8266 NoSDK and espemu

Actual 160 MHz CPU / 80 MHz flash TFT firmware, GCC 12.2.0. Default-off
candidate links with IRAM 30,172/32,768 B (baseline 30,236), DRAM 11,968 B
unchanged, IROM 373,612 B (+1,968). Compiler stack usage: classifier 112 B,
writer 48 B and decoder 48 B; caller chunkTakeRecord 64 B, same as base.
worldSetVoxel 352 B, same as base, plus the called codec frame when active.
These are compiler frame sizes, not runtime high-water measurements. No
new heap allocation; the NoSDK reserved stack remains 6,144 B. The host
budget charged a whole pair even though the codec's own maximum frame is
112 B. A physical stack watermark and low heap validation still matter.

Separate scratch builds enable binary/inline before spawn and cap before
first allocation (baseline original main; no changes to shipping defaults).
Same scripted Riverlands run, 9×9, 212 pairs, virtual FPS over four
intervals per renderer. (No physical board.) The final camera after ring
shifts, resident and total pool capacities agree; final heap is 9,164 B
for all four modes. Final occupancy, not free heap:

| Cap | Data | Used 120 B units | Whole free pairs | HDDA FPS | Y-Sweep FPS | SoA FPS | AoS FPS |
|---|---:|---:|---:|---:|---:|---:|---:|
| off | 204 | 406 | 9 | 6.22 | 18.90 | 5.10 | 5.90 |
| 0 | 204 | 399 | 12 | 6.22 | 18.80 | 5.10 | 6.00 |
| 3 | 204 | 387 | 18 | 6.17 | 18.70 | 5.10 | 6.00 |
| full | 204 | 367 | 28 | 6.17 | 18.30 | 5.10 | 5.97 |

Full cap frees 39 units (4,680 occupied pool B, **not** additional free
heap), with 14 surface records and 32 records having exceptions. Cap 3 frees
19 units (2,280 B), cap 0 seven (840 B). FPS variations are small in this
scene, with Y-Sweep ~3.2% lower at full cap. Only averaged FPS intervals
were collected, not per-frame emulator p95/worst; see
[CSV](benchmarks/live_surface144_espemu.csv). This is one scene and no
controlled board trace or physical timing. Keep cap choice open for Terra's
actual ray eligibility data, more movement and device profiling.

## Checks and reproduction

- Native live codec versus brute-force independent choice oracle (500
  varied chunks, 3 caps), compares every voxel and summaries. First/last
  exceptions, 11/12 surface and 14/15 ordinary boundaries, gaps,
  buried grass, exact inline/air/binary precedence, dirty save refusal and
  enabled/disabled restore, extended promotion, sibling ownership, reserve
  and full-pool failed promotion (narrow/wide ASan/UBSan).
- Native and Render Lab WASM all four renderer frame equality against exact
  packed/extended representation. WASM inspector returns exact voxels,
  accounts units correctly and retains warm cache parity.
- Full native standalone suite passed. Local WASM regression suite passed except the Emscripten simulator look-controls test (local sim.js unavailable); WASI NoSDK simulator test passed. GitHub CI will run the Emscripten test.
- ESP8266 NoSDK link and actual espemu game; physical board, Arduino and ESP32
  compile/hardware are not established by these experiments.

Run tests and benchmark from disposable work directories (the benchmark
deletes local saves):

```sh
g++ -std=gnu++17 -O1 -DENGINE_SMALL_POOL -fsanitize=address,undefined \
    tests/cpp/live_surface_pool_test.cpp -o /tmp/live_surface_test -lm
g++ -std=gnu++17 -O2 -DENGINE_SMALL_POOL -I. tools/live_surface_bench.cpp \
    -o /tmp/live_surface_bench -lm
mkdir -p /tmp/surface-repro
(cd /tmp/surface-repro && ASAN_OPTIONS=detect_leaks=0 /tmp/live_surface_test)
(cd /tmp/surface-repro && /tmp/live_surface_bench >bench.log 2>results.csv)
sh scripts/build-wasm.sh
node tests/javascript/renderlab_surface_pool_test.js
```

For NoSDK reproduction, use separate copies of the baseline and draft tree.
In each scratch copy only, change `world_binary_pool_enabled` and
`world_inline_pool_enabled` initializers in world.h to true. In the draft
copy set `world_surface_cap` initially to 0/3/14; build one ELF per cap
using `OUT_DIR=... bash platforms/nosdk8266/build-nosdk.sh`, package the
ELF with `tools.builder_server.elf_to_nosdk_bin`, pad to 4 MiB with FF, write
`xtensa-lx106-elf-nm -C -n` to nm.txt. Then:

```sh
python3 tools/espemu_renderer_bench.py OUTDIR --emu=/path/to/esp8266emu \
  --downs=5 --seg=7 --tp=26.5,21,14.5 --yaw=3142 --pitch=-300
```

Use original main for off. Do not commit these scratch initializer changes.
No production merge requested.
