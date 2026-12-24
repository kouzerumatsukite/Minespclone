# Engine experiments (draft)

Captured 2026-12-21 19:26 WITA (UTC+08:00). Brainstorm only: no implementation, priority, or roadmap commitment.

## 1. Flash-backed chunk cache in spare OTA space

Try storing chunk records in flash that would otherwise be reserved for OTA, then reading through a PROGMEM-style mapped path where the target can map that region. The hypothesis is that lookup plus copy/decode beats both regeneration and LittleFS. PROGMEM itself does not reserve a writable region or make arbitrary flash offsets directly addressable. Compare mapped reads with the platform's raw flash-read API if mapping is unavailable.

Start with a disposable, read-through cache for generated chunks, not the only copy of edits. Require a dedicated, explicitly reserved region for the exact flash/boot layout. Never write to a merely inactive OTA slot while OTA or rollback still owns it; refuse the experiment if ownership is unclear. Validate seed, generator version, coordinates and record integrity before use; interrupted writes or cache misses should fall back to the normal path. Leave boot, calibration and filesystem regions alone.

**First test:** Same chunks, same hardware and flash clock. Compare cold/warm p50 and p95 load latency, heap peaks, flash erase/write cost and interrupted-write recovery against generation and LittleFS. Include lookup and decode in every timing.

### Which chunks are worth caching?

Measure generation time by terrain and material complexity. Try admitting only records whose expected reuse saves more time than lookup, read, decode and amortized write cost. Compare that policy with caching every generated record on a fixed out-and-back walk. Count hits, bytes written, erase cycles and frame stalls during a simultaneous render and cache fill. On ESP8266, include flash-resident renderer code in that run so instruction-fetch contention is visible.

Keep the active working set in RAM. Consult the authoritative save overlay for edits before using cached generator output. A stale record after a save, seed change or generator upgrade must never resurrect a removed block. Include a mine, save, unload and revisit sequence in the replay.

## 2. Python symbol dependency explorer

Extend the existing [code map](MAP.md) with a Python tool that indexes functions and variables and answers both “what does this symbol use?” and “what uses it?”. Include globals and locals, declarations and definitions, function calls and variable reads/writes. Identify symbols by qualified name and source location rather than spelling alone.

Start with Clang's AST for one real build configuration, using the actual include paths and defines; keep build/target provenance when combining results. Report function-pointer calls, macros, excluded conditional branches and other unresolved edges explicitly rather than implying the graph is complete. Export JSON plus a small text query for forward and reverse edges.

**First test:** A fixture with overloaded functions, shadowed locals, a shared global, one indirect call and a compile-time switch. Check both directions and compare the index of one actual engine symbol against the source.

### Connect source dependencies to the linked image

Start with a reverse query for `worldGetVoxel` and a forward query from a renderer entry point. Show which globals each path touches and where the definitions live. Join the AST index to the matching ELF and linker map using mangled symbols and source locations. Report IRAM, flash, initialized RAM and BSS separately. Flag inlined, folded and unresolved symbols, and count shared callees once.

A practical query is which Plane layout the device selects on fresh boot and where its active specialization landed in a NoSDK8266 build. Compare the call path against the disassembly and linker map. Estimate removable bytes only after rebuilding with the feature disabled. Reachable code can have other callers.

### First explorer (V64df)

[`tools/symbol_deps.py`](../tools/symbol_deps.py) builds the index from Clang's AST through libclang's Python bindings (`pip install libclang`; the compiler headers come from an installed clang). It parses one real build configuration at a time with that build's own flags: `device` is `tools/ui_capture.sh` (the whole device app on the host Arduino mock), `wasm` is `scripts/build-wasm.sh` (Render Lab), `nosdk8266` is `platforms/nosdk8266/build-nosdk.sh` (the bare-metal ESP8266 firmware) and `native` the desktop smoke build. Clang has no Xtensa target in this toolchain, so `nosdk8266` is read with the host target and the build's defines and shim headers. Its ESP8266 `#if` branches are taken, and four statements can't parse: Xtensa register names in two inline asm lines of the shim's `Arduino.h`, and two pointer-to-`uint32_t` casts for DMA descriptors in `device_oled_2bit_impl.h`. These are listed as known errors, and the rest of each function is indexed. The other configurations parse with no errors. Symbols are keyed by Clang's USR, with the qualified name and the definition's file and line; a template specialization such as `renderPlaneSweepAoS<true,1>` is folded into its template.

| Configuration | Function bodies | Edges | Indirect calls | Template-dependent calls | `#if` ranges not taken |
| --- | ---: | ---: | ---: | ---: | ---: |
| device | 1,772 | 24,534 | 81 | 29 | 245 |
| wasm | 677 | 9,632 | 63 | 29 | 102 |
| nosdk8266 | 1,939 | 25,410 | 78 | 32 | 249 |
| native | 510 | 7,587 | 29 | 27 | 126 |

Edges are calls, global reads and writes (assignment, compound assignment, increment), address taken and macros expanded. Calls through function pointers and template-dependent member calls are listed as unresolved, never guessed. Branches under `#if` that the configuration does not take are reported as skipped ranges. With `nosdk8266` in the tree, ESP8266-only code is covered (448 functions appear only there: 32 in `firmware/minespclone`, such as the I2S grey OLED transport `oled2::i2sDmaStart`, and the rest in the bare-metal shims); ESP32 and Arduino-core-only branches are still not.

`python3 tools/symbol_deps.py tree` writes [MAP-TREE.md](MAP-TREE.md): one line per function and global of the `device`, `wasm` and `nosdk8266` configurations, grouped by defining file, with calls, globals read and written, and callers (lists cut at 24 names). [MAP.md](MAP.md) points into it with `(Tn)` after each symbol. The version-bump workflow regenerates both on merge. `query` answers one symbol in either direction with a depth, an edge-kind filter and `--globals`.

**Fixture.** `tests/symbol_deps/symbol_deps_test.py` checks `tests/symbol_deps/fixture.cpp`: two overloads stay two symbols, a global and two shadowing locals stay apart with their own reads and writes, a shared global shows its writer and reader, a call through a function pointer is reported unresolved while the target's address is taken, and `-DFEATURE_X=0` / `=1` index only the branch taken, with the other reported skipped. It then checks the callers of `worldGetVoxel` in the Render Lab build against a text search of the files that build includes, and that `nosdk8266` has only its known errors and indexes `oled2::i2sDmaStart`, which Render Lab doesn't. All checks pass.

**Real queries.** `worldGetVoxel` has five direct callers across the two configurations: `engineStepPhysics`, `glassFaceHidden`, `initNewWorld`, `oled2::gameWorldBegin` (device) and `representative` (Render Lab). Two levels up, `glassFaceHidden` reaches every renderer: `traceRaySpecialized`, `sweepColumn`, `renderPlaneSweepSoA`, `renderPlaneSweepAoS` and `renderHorizontalSweep`. Forward from `engineRenderViewport` two levels deep, the paths touch 48 globals; 23 template-dependent calls on those paths (mostly `PlaneMask<N>` members) stay unresolved.

Not done yet: joining the index to the linked ELF and map file for IRAM, flash, DRAM and BSS per symbol, and configurations for the ESP32 and the Arduino ESP8266 core.

## 3. Cheaper far subchunks

Explore making distant render-only subchunks cost half a slot. The current 2-bit voxel plane alone needs 128 B for 8×8×8 voxels. Our allocator's half-slot is 120 B; the existing packed record already costs a full 240 B slot with palette and traversal summaries (complex chunks use 360 B). Two bits per voxel is therefore not enough by itself to hit the half-slot target.

Compare two candidates: lossless encoding with a strict size cap and a normal-slot fallback, versus a coarse render-only representation (e.g. 4×4×4 cells or occupancy/material summaries). Count headers, indexes and any retained masks in the 120 B budget. A coarse representation must not answer collision, mining or edits; upgrade to full resolution as chunks approach the player. Check silhouette pops, holes and thin features when changing tiers.

**First test:** Report the fraction fitting in 120 B and actual pool savings on the same seeds, then run a fixed walk/turn/dig replay and measure frame time, loads/evictions and image differences versus full resolution.

### First candidate for a lossless half slot

Start with an 8×8×8 subchunk containing air and one other material. Store one byte for each XZ position, with bit Y set for a non-air voxel. That byte also serves as the vertical occupancy mask. For two non-air materials the same plane selects the material and occupancy is implicitly full. Keep all-air cells in the existing known-air state.

| Proposed field | Bytes |
| --- | ---: |
| 512 material bits, grouped vertically | 64 |
| Four `y4` and sixteen `y2` entries | 20 |
| `l3` and `y_summary` | 2 |
| Two palette entries | 2 |
| Subtotal | 88 |
| Remaining within 120 B | 32 |

The remaining 32 B must cover any in-record tags, alignment and extra fields. Charge any side tables separately. Check the actual layouts in [types.h](../firmware/minespclone/src/core/types.h) and the allocation paths in [world.h](../firmware/minespclone/src/world/world.h).

**Addressing is the main open question.** Today `ChunkColumn::slot_idx` identifies a full slot. The allocator uses `poolHalfTake` for overflow attached to a full record. Two independent residents need a half selector, a format discriminator and independent lifetime tracking. An ESP8266 with 252 physical slots can have 504 half positions, beyond an 8-bit index. Compare a packed side bitmap against widening every index. One extra byte for each of four indices per column costs 4,356 B at 33×33, even for unloaded cells. Include that cost when comparing the two designs.

In an ideal pool of 100 slots, 100 ordinary packed records or 200 binary records fit. An equal mix fits 66 of each in 99 slots. These bounds assume perfect pairing and exclude reserved slots, fragmentation, overflow records and upgrade space. Releasing or editing one half must preserve its neighbor, even when the other half holds overflow data.

### Measure eligibility before changing the allocator

1. Replay the same seeds across every terrain preset. Count distinct block IDs including air for each loaded subchunk. Separate known air, uniform solids, air plus one material, two non-air materials, three or four materials, and more complex records.
2. Record the distribution among visible residents and among all residents over time. Include caves, tree canopies and player edits. Weight by time resident so repeated loads of one thrashing cell do not dominate the result.
3. Replay allocation and eviction with a fixed byte budget. Subtract side tables, count stranded halves and failed promotions, and keep edit reserves available. Compare visible holes, eviction rate and turn recovery against the current allocator.
4. Proceed to a host prototype if usable capacity improves. Require identical voxel reads, occupancy queries, collision, edits and saved-world round trips. Check the case where a third material requires promotion while the pool is full.

### Survey results (V64ch, steps 1 and 2)

Measured on the host with [`tests/cpp/subchunk_kinds_survey.cpp`](../tests/cpp/subchunk_kinds_survey.cpp) at V64cc. Generated: every preset at its newest generator version, five seeds, the inner 14×14 of 16×16 columns. Resident: the V64 R0 path (settle, walk, 180° turn, walk back, dig) plus a small four-block build, seeds 1 and 42, counted every 80 ms frame, so a cell counts only for the time it is resident. Visible means the renderer read its slot that frame. Shares are of data subchunks (known air left out).

| Subchunk kinds | Generated | Resident, 12×12, 212 slots | Visible |
| --- | ---: | ---: | ---: |
| Uniform solid | 0.9 % | 0.8 % | 0.0 % |
| At most two IDs, air counted | 22.1 % | 27.1 % | 34.2 % |
| Extended (five or more) | 16.3 % | 22.8 % | 31.2 % |

Uniform solids are all stone, nearly all in Mountains. Bedrock at y = 0 keeps every bottom subchunk mixed, and a 32-block world has little deep stone.

Pool units per 100 resident data subchunks (12×12 window, 212 slots; the 5×5 and 9×9 runs agree within a few units):

| Design | Units | Change |
| --- | ---: | ---: |
| Today: packed 2, extended 3 | 223 | |
| Binary record | 196 | −12 % |
| 0-unit uniform state | 221 | −1 % |
| Binary and uniform | 195 | −13 % |
| Implicit bedrock floor | 207 | −7 % |
| Implicit floor and binary | 165 | −26 % |
| Visible IDs, own subchunk only, binary | 196 | −12 % |
| Visible IDs with neighbours, binary | 158 | −29 % |
| Visible IDs with neighbours, binary and 0-unit buried state | 145 | −35 % |

- **Uniform state.** Almost no gain; not worth a format of its own.
- **Binary.** About a third of compact subchunks qualify, so binary reaches roughly 12 % of the 31 % that would be saved if every compact subchunk fitted one unit. Ocean gains most (205 → 154). Superflat gains nothing.
- **Why extended is common.** 40 % of generated extended subchunks hold exactly air, bedrock, stone, dirt and grass: a surface within 8 blocks of bedrock. Tree canopies (wood, leaves) make most of the rest. An implicit bedrock floor (bedrock can't be mined and is generated only at y = 0) turns many of them packed with no allocator change; Superflat drops from 300 to 200.
- **Visible IDs only.** A buried voxel only needs to stay occupied, so it can take any visible ID; a buried subchunk becomes uniform. Judged inside the subchunk alone this gains nothing, because the 296 border voxels of an 8×8×8 subchunk always count as exposed. Judged against loaded neighbours it is the largest saving and covers the bedrock floor, but the record then depends on its neighbours. In the 12×12 run, neighbour loads, evictions and edits exposed a buried voxel 1,115 times in 7,668 frames (784 needing a larger record), against 92 promotions from the subchunk's own edits under the local rule. Unloaded neighbours counted as see-through (Unknown chunks Air). Each such promotion is a rebuild from the generator or the save, and a lossy record must be promoted before any edit or save.
- **Not measured.** The read-path cost of a format or y = 0 check, fragmentation, and the 8-bit half index on ESP8266 (a 212-slot pool has 424 halves).

### Near full, far binary (V64ck)

The owner's policy: every chunk loads full. A far chunk, more than R columns from the player's column, whose six neighbours are resident and whose visible IDs judged against them are at most two, is demoted to a binary record in RAM. It is promoted back to full, a rebuild from the generator or the save, when it comes within R columns, when a visible ID it lacks shows up, or, with Unknown chunks Air (the default), when a neighbour unloads and opens a face. With Fog, rays stop at the unloaded neighbour, so an unload exposes nothing. The same policy was also run with buried judged against the generated terrain instead of the resident neighbours (height). Part 3 of the survey tool (`./subchunk_kinds_survey policy`), same path, presets and seeds. Units are for the same resident set, so a saving means room for more residents in the same pool.

| 12×12 window, 212 slots | Units per 100 | Binary share | Peak units of 424 | Promotions per s |
| --- | ---: | ---: | ---: | ---: |
| Today | 224 | | | |
| Binary everywhere, exact IDs | 199 | | | |
| Near 1, resident neighbours, Air | 189 | 28 % | 409 | 2.48 (1.79 from neighbour unloads) |
| Near 1, resident neighbours, Fog | 179 | 38 % | 397 | 0.72 |
| Near 2, resident neighbours, Air | 199 | 20 % | 414 | 2.77 (1.66 from neighbour unloads) |
| Near 1, height | 155 | 59 % | 386 | 0.75 |
| Near 2, height | 166 | 49 % | 394 | 1.23 |
| Height everywhere, no near ring | 140 | | | 0.17, own edits |

At 9×9 with 76 slots the pool is tighter, so fewer chunks have all their neighbours resident: near 1 with resident neighbours reaches 207 (Air) and 197 (Fog), while near 1 with height reaches 160. Loads ran at 6.9 per second there and 9.7 at 12×12; demotions at 2 to 7 per second, all in-RAM conversions.

- **Near ring.** Promotions from exposure dropped to zero in every run: the dig and the build happen within one column of the player, where chunks stay full. What is left is promotion on approach, about 0.7 per second at R = 1 while walking.
- **Resident neighbours.** Requiring every neighbour to be resident keeps many far chunks full, mostly at the window edge and when the pool is full. With Unknown chunks Air, a neighbour unload forces a rebuild, 1.3 to 1.8 per second.
- **Height.** Judging buried against the generated terrain needs no neighbour to be resident and never reacts to loads or unloads. It saves the most (224 → 155 at R = 1) with the fewest rebuilds. It still has to honour saved edits in neighbouring chunks, and with R = 1 an edit on the far border of the next column could reach a chunk two columns away; R = 2 rules that out.
- **Peak.** The conversion in flight (the new record allocated before the old one is freed) stayed within the pool in every run; the pool was full anyway, so the peak tracks the pool size.

### Closed window edges for far binary records

Proposed follow-up to [PR #114](https://github.com/kouzerumatsukite/Minespclone/pull/114). Can more far subchunks fit in one 120-byte unit if the visibility check ignores faces pointing out of the active XZ window?

A straight ray that starts inside the window and terminates on exit cannot enter a voxel through the outward face of the perimeter. Use this fact only when classifying materials for distant rendering. An edge subchunk still loads full, must lie outside the near ring and must fit the existing two-ID rule, including air. Continue to protect collisions, edits and saves with full data.

For a square of side N, the perimeter contains 4N − 4 columns. That is 32 of 81 at 9×9 and 44 of 144 at 12×12. These counts describe the opportunity. The survey should count how many resident records actually become eligible.

#### Face classification

| Adjacent cell | How to classify the face |
| --- | --- |
| Beyond the horizontal window | Treat this face as closed and waive its neighbour residency check. At a corner this applies to both outward faces. |
| Inside the window, resident | Use the existing voxel rule. Air or glass exposes the face. |
| Inside the window, unknown | Keep the current eligibility and promotion rules for the selected Air or Fog policy. |
| Above or below the world | Preserve air above and solid below. |

In [policySample](../tests/cpp/subchunk_kinds_survey.cpp), classify XZ bounds **before** ring lookup. The current `known` predicate returns false for both a missing interior neighbour and an out-of-window neighbour. Track those cases separately. Update both `nbKnown` and the visible-ID masks. Changing only the residency gate leaves outward faces exposed under Air. Returning true from `known` alone could send invalid coordinates to `worldGetVoxel`. Keep the boundary rule local to the survey's classification logic.

#### When the ring shifts

For a shift of one column toward +X, the old east edge moves from local X = N − 1 to N − 2. Its +X face now borders the incoming column. Under Air, a still-unloaded incoming neighbour can expose that face immediately. Under Fog, recheck when the neighbour becomes visible. Loading air or glass can expose a previously hidden material even without a player edit.

- Track records by world coordinates across shifts. Recheck the retained strip that lost boundary protection on each moved axis. Handle both signs and deduplicate the corner on a diagonal shift. Follow each completed axis in [shiftWorldRingImpl](../firmware/minespclone/src/world/world.h), including a partial shift if saving the next outgoing strip fails.
- Keep the binary record only while the existing policy permits it and its palette covers every newly visible ID. A new ID can require reconstruction even if the resulting palette still fits two IDs. Count the rebuild and any immediate demotion.
- For a later renderer prototype, restore from authoritative terrain plus saved edits before exposing an invalid face. If restoration fails, keep that cell unavailable and retry. Preserve the old data until replacement succeeds. A one-column shift touches O(N) boundary columns per axis. Record reconstruction cost separately.

#### Survey protocol

Extend part 3 of `tests/cpp/subchunk_kinds_survey.cpp` first. Keep the original policies as controls and add a closed-edge variant for each combination of R = 1 or 2 and Unknown Air or Fog. Reuse the same resident trace, presets, seeds 1 and 42, and the 9×9 / 76-slot and 12×12 / 212-slot runs. Keep the Height result as a separate comparison. Run `./subchunk_kinds_survey policy` from an isolated working directory.

1. Reproduce the 12×12 R = 1 controls of 189 units per 100 residents under Air and 179 under Fog. Compare each variant against its matching control.
2. Report binary share, newly eligible edge residents, units per 100 residents, peak units during conversion and promotions per second. Separate former-edge rebuilds from approach, ordinary neighbour unloads and edits. Record the worst burst per shift as well as the average.
3. Include a corner, a diagonal shift, a reversal and a saved edit that exposes a third material across the old edge. Check that an unknown cell one column inside the window still follows the original policy.
4. Decide whether the saved units justify the extra rebuilds. The survey models storage on an existing trace. A later prototype should compare RGB565 frames against full records through the same shifts, measure p95 frame time and verify allocation failure recovery before enabling this in firmware.

#### Survey results

The closed-edge survey is implemented in part 3 of the host tool. Firmware and save formats remain unchanged. Build and run from a fresh scratch directory because the survey deletes its local `saves` directory.

```sh
g++ -std=gnu++17 -O2 tests/cpp/subchunk_kinds_survey.cpp -o subchunk_kinds_survey -lm
# From an isolated scratch directory, using the executable's absolute path
/path/to/subchunk_kinds_survey policy-check
/path/to/subchunk_kinds_survey policy
```

The policy run also checks a real region-store save and readback of a neighbour edit. Focused checks cover corner closure, diagonal movement, reversal, an unknown interior neighbour, and a saved removal exposing a third material across a former edge. The path survey uses all presets, seeds 1 and 42, 426 frames per world at 80 ms per frame, including the existing walk, turn, dig and build. Each window has 7,668 sampled frames over 613.44 simulated seconds. The original 12×12 R=1 controls reproduce 189 Air and 179 Fog units per 100 data residents.

##### 9×9 window, 76 slots

| Policy | Units / 100 | Binary share | Peak units | Demotions/s | Promotions/s |
| --- | ---: | ---: | ---: | ---: | ---: |
| near 1, Air | 206.679 | 12.756% | 146 | 2.289 | 2.038 |
| near 2, Air | 218.121 | 3.661% | 147 | 0.823 | 0.791 |
| near 1, Fog | 197.411 | 20.572% | 145 | 2.109 | 0.789 |
| near 2, Fog | 216.093 | 5.125% | 147 | 0.781 | 0.417 |
| height, near 1 | 159.928 | 54.156% | 143 | 5.163 | 0.857 |
| height, near 2 | 184.448 | 33.284% | 145 | 4.612 | 1.588 |
| edge 1, Air | 193.261 | 24.541% | 146 | 3.899 | 3.360 |
| edge 2, Air | 204.703 | 15.446% | 147 | 2.796 | 2.475 |
| edge 1, Fog | 180.096 | 35.868% | 144 | 3.115 | 0.804 |
| edge 2, Fog | 199.034 | 20.184% | 146 | 2.634 | 1.356 |

Promotion causes per simulated second. Loads were 6.912/s at 9×9 and 9.717/s at 12×12.

| Policy | Near | Unload | Exposure | Edit | Former edge |
| --- | ---: | ---: | ---: | ---: | ---: |
| near 1, Air | 0.747 | 1.291 | 0.000 | 0.000 | 0.000 |
| near 2, Air | 0.399 | 0.391 | 0.000 | 0.000 | 0.000 |
| near 1, Fog | 0.782 | 0.000 | 0.007 | 0.000 | 0.000 |
| near 2, Fog | 0.414 | 0.000 | 0.003 | 0.000 | 0.000 |
| height, near 1 | 0.857 | 0.000 | 0.000 | 0.000 | 0.000 |
| height, near 2 | 1.588 | 0.000 | 0.000 | 0.000 | 0.000 |
| edge 1, Air | 0.747 | 1.650 | 0.000 | 0.000 | 0.963 |
| edge 2, Air | 1.322 | 0.755 | 0.000 | 0.000 | 0.398 |
| edge 1, Fog | 0.791 | 0.000 | 0.010 | 0.000 | 0.003 |
| edge 2, Fog | 1.348 | 0.000 | 0.007 | 0.000 | 0.002 |

Observed shifts 108, with no diagonal shifts in this trace. The focused corner and diagonal checks cover that case separately.

| Closed policy | Units saved / 100 vs control | Newly eligible record-frames | Distinct records | Former-edge rebuilds | Shift sample / delayed | Mean / worst per shift |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| edge 1, Air | 13.418 | 56605 | 1180 | 591 | 580 / 11 | 5.472 / 14 |
| edge 2, Air | 13.418 | 56605 | 1180 | 244 | 244 / 0 | 2.259 / 7 |
| edge 1, Fog | 17.315 | 56605 | 1180 | 2 | 0 / 2 | 0.019 / 1 |
| edge 2, Fog | 17.059 | 56605 | 1180 | 1 | 0 / 1 | 0.009 / 1 |

##### 12×12 window, 212 slots

| Policy | Units / 100 | Binary share | Peak units | Demotions/s | Promotions/s |
| --- | ---: | ---: | ---: | ---: | ---: |
| near 1, Air | 189.324 | 28.322% | 409 | 4.084 | 2.481 |
| near 2, Air | 199.399 | 19.729% | 414 | 3.935 | 2.770 |
| near 1, Fog | 178.836 | 37.784% | 397 | 3.881 | 0.719 |
| near 2, Fog | 189.863 | 28.259% | 405 | 3.733 | 1.162 |
| height, near 1 | 155.000 | 59.002% | 386 | 6.819 | 0.747 |
| height, near 2 | 166.448 | 49.078% | 394 | 6.689 | 1.226 |
| edge 1, Air | 177.409 | 38.347% | 409 | 6.715 | 4.331 |
| edge 2, Air | 187.484 | 29.753% | 413 | 6.566 | 4.620 |
| edge 1, Fog | 165.700 | 48.998% | 394 | 5.363 | 0.727 |
| edge 2, Fog | 176.731 | 39.469% | 402 | 5.215 | 1.172 |

Promotion causes per simulated second. Loads were 6.912/s at 9×9 and 9.717/s at 12×12.

| Policy | Near | Unload | Exposure | Edit | Former edge |
| --- | ---: | ---: | ---: | ---: | ---: |
| near 1, Air | 0.686 | 1.795 | 0.000 | 0.000 | 0.000 |
| near 2, Air | 1.107 | 1.663 | 0.000 | 0.000 | 0.000 |
| near 1, Fog | 0.714 | 0.000 | 0.005 | 0.000 | 0.000 |
| near 2, Fog | 1.157 | 0.000 | 0.005 | 0.000 | 0.000 |
| height, near 1 | 0.747 | 0.000 | 0.000 | 0.000 | 0.000 |
| height, near 2 | 1.226 | 0.000 | 0.000 | 0.000 | 0.000 |
| edge 1, Air | 0.686 | 2.285 | 0.000 | 0.000 | 1.360 |
| edge 2, Air | 1.107 | 2.155 | 0.000 | 0.000 | 1.358 |
| edge 1, Fog | 0.717 | 0.000 | 0.007 | 0.000 | 0.003 |
| edge 2, Fog | 1.162 | 0.000 | 0.007 | 0.000 | 0.003 |

Observed shifts 72, with no diagonal shifts in this trace. The focused corner and diagonal checks cover that case separately.

| Closed policy | Units saved / 100 vs control | Newly eligible record-frames | Distinct records | Former-edge rebuilds | Shift sample / delayed | Mean / worst per shift |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| edge 1, Air | 11.915 | 128749 | 1635 | 834 | 816 / 18 | 11.583 / 30 |
| edge 2, Air | 11.915 | 128749 | 1635 | 833 | 816 / 17 | 11.569 / 30 |
| edge 1, Fog | 13.136 | 128749 | 1635 | 2 | 0 / 2 | 0.028 / 1 |
| edge 2, Fog | 13.132 | 128749 | 1635 | 2 | 0 / 2 | 0.028 / 1 |

Units are 120 B each. Savings are time-weighted pool use per 100 data residents, compared with the matching open-edge control. Distinct records are counted separately in each world. Eligibility counts require a far perimeter record that fails the original policy and passes the closed policy. Binary share is the actual modeled binary residency over data resident-frames. The allocated pool size stays fixed.

A former-edge rebuild is counted when re-closing the record's original outward faces would have kept its binary record valid. The check includes the Air residency gate and the visible palette. A new ID requires a rebuild even if the new palette could still fit two IDs. A delayed rebuild is charged to the observed shift that opened the face. The worst burst includes delayed rebuilds attributed to that shift. Near approach and edit promotions take precedence. Ordinary unloads and other exposure promotions are reported separately by the command. A shift is an observed change in the window origin between samples, so multiple internal axis steps within a frame can be coalesced.

#### Interpretation and next validation

Fog is the better candidate for a prototype. At 12×12, R=1 saves 13.136 units per 100 residents (about 1,576 B) and has two former-edge rebuilds across the trace. Air saves 11.915 units (about 1,430 B) but has 834 former-edge rebuilds, with a worst burst of 30 per observed shift. At 9×9 the same tradeoff holds. Height remains a separate comparison and saves more in this trace, with different assumptions about generated neighbours and edits.

The survey models conversions on the existing full-record residency trace. Peak units use the existing single-conversion scratch estimate and do not model allocator fragmentation or simultaneous allocations. No binary records are allocated, and the survey does not measure reconstruction time, p95 frame time, RGB565 parity, or device performance. Before enabling the policy, prototype restoration from generation plus saved edits, compare frames through shifts, measure p95 frame time and test allocation failure while retaining the old record.


## 4. Walk sideways from a ray hit

Trace a pixel from the camera. When it hits a voxel, try walking right along the scanline while adjacent rays still intersect that voxel. At the first miss, trace again from the camera. If that fresh trace finds a nearer voxel whose footprint extends left into pixels already painted, walk left to repair those pixels, then resume right.

**Main risk:** Intersection with the reused voxel doesn't prove it is the nearest visible hit. A thin foreground object can hide entirely inside the reused span, so an endpoint retrace and a left repair may both miss it. Start with an instrumented Render Lab or host prototype and compare each pixel to an independent HDDA ray. Only skip a ray when there is a conservative proof that its path up to the reused hit is empty; otherwise retrace. Treat transparent blocks, face/UV shading, fog and unloaded chunks as separate parity cases.

**First test:** An isolated wall, a one-pixel foreground occluder, diagonal rays and glass. Require identical normal RGB565 output for any exact variant. Report retraced rays, corrected pixels, traversal visits and time; bound repair work so a hard scene can fall back to normal tracing.

### Reuse empty-space proofs across the scanline

[Render Lab's Plane cache](../firmware/minespclone/src/render/renderer.h) already records empty cubes and checks proof revisions. Try borrowing that evidence for adjacent pixels. Use the projected voxel footprint to bound the candidate span. For each neighbor, intersect its own ray with the candidate and verify that current empty cubes cover the entire ray segment up to the entry face. A gap, stale proof, unknown cell, transparent crossing or ambiguous boundary tie sends that pixel through normal tracing.

Recompute the face, UVs, depth and fog for each accepted pixel. Preserve traversal budgets and first-unknown demand reporting. Compare against independent HDDA rays with the same scene and camera. Record the fraction of rays accepted, proof lookup cost and p95 frame time. A wall should expose the best case. Foliage, glass and a narrow foreground post should expose both overhead and incorrect reuse.

## 5. Adaptive subchunk representation

Use the results of experiment 3 to decide when changing representation helps the [view distance profiles](VIEW_DISTANCE_PRESETS.md). Keep the byte budget fixed and ask whether the player sees more continuous terrain through a walk, a quick turn and a dig.

### Pool Budget in 120-byte units

The proposal is to preallocate the voxel pool at world initialization and let the number of resident subchunks vary with their contents. Streaming, editing and eviction all draw from that allocation. Window metadata, allocator bookkeeping and scratch memory need separate RAM budgets.

The current [pool layout](../firmware/minespclone/src/core/types.h) uses 240-byte slots and 120-byte overflow halves. Use the half as the accounting unit (`POOL_UNIT_BYTES = 120`). The proposed binary record would make a half independently addressable as described in experiment 3.

| Representation | Units | Pool bytes | Eligibility |
| --- | ---: | ---: | --- |
| Known air | 0 | 0 | Confirmed empty, tracked in window metadata |
| Binary, proposed | 1 | 120 | One or two block IDs, counting air when present |
| Packed | 2 | 240 | Up to four block IDs |
| Extended | 3 | 360 | Packed base plus a separate overflow unit |
| Coarse, experimental | 1 | Up to 120 | Distant visual approximation only |

For exact residents, `used units = binary + 2 × packed + 3 × extended`. Count overflow once. A binary record with 88 bytes of fields still occupies one whole unit.

**Example.** A 24,000 B pool provides 200 units. Its theoretical capacity is 200 binary, 100 packed or 66 extended subchunks. A mixed workload can spend the same budget on 130 residents.

| Residents | Calculation | Units used |
| --- | --- | ---: |
| 80 binary | 80 × 1 | 80 |
| 30 packed | 30 × 2 | 60 |
| 20 extended | 20 × 3 | 60 |
| **130 total** | | **200** |

This example fills every unit. A running world also needs room for edits. Preserve the existing four-slot reserve as four completely free pairs (eight units, 960 B) in the first prototype. That leaves at most 192 units for ordinary streaming in this example. The reserve lives inside the allocation.

### Pool ownership and relocation results

Following [PR #120](https://github.com/kouzerumatsukite/Minespclone/pull/120), the host prototype now releases a binary half when its last block is removed. The known-air handle retains the dirty flag and the removal survives a region-store round trip. A sibling remains intact. The test independently reconstructs all live half and whole-pair owners and checks the allocator bitmaps and unit equation after each stress operation and allocation attempt.

The prototype can move one unpinned binary owner into an open half of another split pair. It verifies the 120 B copy, invokes the publication hook, updates the owner and releases the old half. The hook models cache invalidation and can reject publication. A failed publication leaves the source intact. Extended overflow may occupy the destination's sibling; overflow itself never moves. The caller must provide all live owners and exclude readers during publication. The replacement transaction pins its target and verifies the replacement before releasing it. Tests cover both packed and extended promotions with a rejected publication.

The test uses a 40-pair pool with four pairs reserved for edits. A deterministic synthetic request sequence starts with four whole pairs free and fragmented remaining pairs. Both runs use the same 500 scheduled steps, seed `0x120abcd`, pinned owners and request types. Pinned steps are skipped. Successful loads and subsequent releases can diverge between runs. These are host allocation measurements, with no world streaming or renderer.

| Metric | Baseline | One relocation |
| --- | ---: | ---: |
| Successful requests | 268 | 242 |
| Refused for capacity / fragmentation / reserve | 0 / 118 / 68 | 0 / 0 / 212 |
| Scheduled releases of live owners | 246 | 224 |
| Peak units, including temporary copies | 72 | 72 |
| Committed moves / bytes copied | 0 / 0 | 40 / 4,800 |
| Owner / slot probes | 0 / 0 | 1,742 / 806 |
| Host p95 allocation latency | 4.90 µs | 8.00 µs |

Timing includes encoding and allocation and varies with host load. The relocation resolves the targeted 240 B and 360 B fragmentation cases while preserving the reserve. The mixed route produced fewer successful loads overall. Keep relocation experimental until a representative streaming trace establishes a benefit. The separate 1,200-operation stress run rejected 492 requests for capacity and 150 for fragmentation, with all owners intact and a peak of 80 units.

Run from the repository root. The test clears `saves` in its working directory.

```sh
work=$(mktemp -d) || exit 1
g++ -std=gnu++17 -O2 tests/cpp/pool120_test.cpp -o "$work/pool120_test" -lm &&
  (cd "$work" && ./pool120_test)
```

#### Reference layout review

A candidate device reference keeps the existing pair index in `slot_idx[sy]` and adds a packed two-bit tag per window entry. Tag 00 denotes a full pair, 01 and 10 denote binary sides 0 and 1, and 11 remains reserved. Known air and unloaded entries use the existing residency states. Dirty bits remain independent. An 8-bit ESP8266 pair index covers 252 pairs; the side tag distinguishes all 504 half positions. Wider targets retain their existing `PoolSlot` width.

With four vertical entries per column, a contiguous tag table costs one byte per XZ column before allocation overhead. Widening every 8-bit index to 16 bits costs four bytes per column.

| Window | Two-bit tags | Widened index overhead on ESP8266 |
| --- | ---: | ---: |
| 9×9 | 81 B | 324 B |
| 12×12 | 144 B | 576 B |
| 33×33 | 1,089 B | 4,356 B |
| 63×63 | 3,969 B | 15,876 B |
| 255×255 browser limit | 65,025 B | Existing indices are already 16-bit |

The host handle is 8 B. Its size is not the proposed device reference cost. A reverse table mapping each half to a window entry would cost 4S bytes with 16-bit entries, or 8S with 32-bit entries. At 252 pairs that is 1,008 B for 16-bit entries. The browser's maximum window needs 32-bit entries, costing 30,752 B at 3,844 pairs. The host implementation scans the supplied owners and pool slots, with no reverse table.

Before integration, add tag storage to window allocation and ring handling, audit all direct `slot_idx` readers in world, rendering, physics, persistence and inspectors, and route releases through the tagged reference. Invalidate cached addresses and revisions when publishing a move. Measure target stack high-water usage and account for tag allocation, lookup and temporary storage. Firmware and device settings remain unchanged.

### Allocation and edits

Keep the [existing allocator](../firmware/minespclone/src/world/world.h) organized as aligned pairs. Binary records and overflow can share a pair. Prefer filling a partly occupied pair first. A packed base needs a whole pair, and its overflow may live elsewhere. Two free halves in different pairs cannot satisfy a packed request. Track free units, free whole pairs and failed allocations due to fragmentation separately.

- **Third block ID.** A binary resident grows from one to two units. If its sibling is occupied, acquire a free pair, encode the edited data and verify it before publishing the new reference. Release the original half only after success. Peak demand can exceed the final net increase of one unit.
- **Fifth block ID.** Acquire a third unit for overflow before changing the packed record. If space runs out, preserve the previous voxels, neighboring half, dirty state and slot references. Defer the edit or report failure.
- **Fewer block IDs.** Repack when the savings justify conversion. Release overflow once all voxels fit the smaller palette. Preserve unsaved removals even when the last block becomes air.

Exercise promotion with a shared pair, scattered free halves, a full pool and repeated placement/removal across the palette thresholds. Verify both sides of each pair after eviction and save/reload. Record peak units during transitions alongside steady use.

### 120-byte allocator host prototype

The first allocator experiment uses the existing paired pool in [world.h](../firmware/minespclone/src/world/world.h). The host-only [prototype](../tests/cpp/pool120_prototype.h) and [test](../tests/cpp/pool120_test.cpp) allocate independently owned binary halves alongside packed and extended records. Firmware and save formats are unchanged. The binary codec stores 64 B of vertical material bits, 22 B of summaries and 2 B of palette in a 120 B half. The remaining 32 B are padding. Known air uses no pool space.

The test writes and reads a saved source and an adjacent tunnel through the region store. The tunnel exposes a third material omitted from the closed-edge visual surrogate. The caller supplies the restored source, including saved edits. Replacement verifies the result before releasing the previous owner and retains the dirty flag. The test models a pending fog bit on the affected face until restoration succeeds. This is a host model, with no renderer integration.

| Scenario, 40 pairs / 9,600 B | Result |
| --- | --- |
| All 80 halves occupied, target sibling occupied | Promotion refused; old data and dirty state retained. |
| One far half evicted | Promotion still refused. |
| Both far siblings evicted | A whole pair becomes available. A failed dirty save retains its owner. After a successful save, promotion succeeds with nearby records intact. |
| 38 free halves in other pairs | Promotion refused with the target sibling occupied. |
| Target sibling free | Staged in-place growth succeeds with no free whole pair. |
| Four pairs reserved for edits | Streaming stops at the reserve. Promotion consumes one pair without evicting residents. |
| Extended overflow shares a half with a binary | Releasing the extended record preserves the binary sibling. |
| Mixed allocation and replacement stress | 1,200 operations, 634 rejected allocations, all surviving owners verified. |

A packed replacement needs a 240 B pair before releasing an occupied binary half. With no reserve and an occupied sibling, this example loses two far binary residents to obtain that pair. A free sibling permits staged conversion in place. Extended records also need an overflow half. The four-pair reserve costs 960 B of streaming capacity in this example.

The prototype uses an 8 B handle on this host, including format, half index, slot and dirty flag. Production window reference encoding and its side-table cost remain open. In-place growth stages a 240 B packed record and a 256 B verification buffer; the caller also supplies 256 B of raw data. Separate replacement can require 240 or 360 B of pool space while the old owner remains live. Stack usage on the device has yet to be measured.

Run the test from an isolated scratch directory because it clears its local `saves` directory.

```sh
g++ -std=gnu++17 -O2 tests/cpp/pool120_test.cpp -o pool120_test -lm
/path/to/pool120_test
/path/to/pool120_test bench
```

The optional host benchmark times 5,000 binary allocation, promotion, demotion and release cycles, including codec verification. One Windows host run took 60.77 ms (12.15 us/cycle) while other checks were running. Timing varies with host load. Device timing, actual eviction ordering, frame parity and allocator integration remain untested.

### 120-byte pool implementation handoff

The host ownership and relocation checks are complete. See [pool ownership and relocation results](#pool-ownership-and-relocation-results) for measurements and the reference-layout review.

**Start here.** Extend the [host prototype](../tests/cpp/pool120_prototype.h) and [pressure test](../tests/cpp/pool120_test.cpp) from [PR #119](https://github.com/kouzerumatsukite/Minespclone/pull/119). The first deliverable is a tested allocator for exact records with a fixed byte budget. Keep current device settings, save bytes and firmware behaviour unchanged in this step. Measure each later change against that baseline. Cutoffs, implicit bedrock, sparse exceptions and visibility-based substitutions can be evaluated independently.

#### 1. Prove ownership and accounting on the host

Use the paired allocator in [world.h](../firmware/minespclone/src/world/world.h). A pool of S existing slots contains S aligned pairs, 2S units and 240S bytes. The byte allocation stays fixed as records come and go. Keep the four-pair edit reserve inside that budget. At 40 pairs, ordinary streaming may occupy at most 72 of 80 units, and fragmentation can reduce that limit further.

- **First regression.** Allocate two binary siblings. Remove the last block of one through `pool120::replace`. Its current binary fast path accepts an all-air palette and keeps the half. Require known air, zero owned units, one newly free half, an intact sibling and a dirty removal that survives save/reload. Repeat with the other sibling and require the whole pair back. Preserve the distinction between unknown and known air.
- **Reference contract.** For a nonzero half handle `h`, use `unit = h - 1`, `pair = unit >> 1` and `side = unit & 1`. Zero means no half. Keep whole-slot indices and their `INVALID_SLOT` sentinel separate. A split pair can hold two independent binary records, two overflow halves or one of each. Each live half has exactly one owner. A packed or extended base exclusively owns its whole pair.
- **Check after each committed operation and each failed attempt.** Walk the live owners, reject duplicates and compare their occupied positions with the allocator bitmaps. Require `binary + 2 × packed + 3 × extended + poolFreeHalves() = 2S`. Count each extended overflow once. Check `poolFreeCount()` separately for whole pairs. An empty pool has S whole pairs, zero split pairs and zero live units.
- **Exercise transitions.** Count air as an ID when present. Test 0 owned units → 1 → 2 → 3 and back, including a binary of two solid IDs. For edits, stage the new record, verify all 512 IDs and occupancy summaries, publish the reference, then release superseded storage. In-place growth needs a free sibling and verified staging before overwrite. On failure preserve the original owner, dirty flag and data, release temporary claims and defer the edit. Never clear dirty on conversion.
- **Exercise pressure.** Test streaming at the reserve boundary for binary, packed and extended requests, including overflow that would split another whole pair. Allow edits to draw on the reserve. If fewer than four pairs remain, prevent streaming from consuming further whole pairs until the reserve recovers. Track reserve refusals separately from exhausted capacity and fragmentation.

Run the existing stress sequence and saved-tunnel case alongside the new assertions. The test deletes its working directory's `saves` folder. Start this command at the repository root. It runs the test in a fresh temporary directory.

```sh
work=$(mktemp -d) || exit 1
g++ -std=gnu++17 -O2 tests/cpp/pool120_test.cpp -o "$work/pool120_test" -lm &&
  (cd "$work" && ./pool120_test)
```

Report the seed or deterministic sequence, operation and rejection counts by cause, peak units including replacements, free whole pairs and any mismatches. A rejected edit with intact owners is an expected pressure outcome. A lost edit, stale reference or leaked unit is a failure.

#### 2. Compare one relocation with the baseline

This is a proposed host experiment. In #119, 38 scattered free halves could still leave no pair for a packed replacement. Retry that case with lazy compaction enabled and disabled. Try in-place growth and ordinary allocation first. Only consider moving a record when fragmentation blocks an otherwise affordable pair request. Respect the reserve and include any required overflow in the budget.

```text
Before   [ A | free ] [ B | free ]
After    [ A | B    ] [   free   ]
```

Move at most one independent binary owner per allocation attempt. Choose a source that will free a whole pair and an open half in a different split pair. Skip pinned or in-flight owners and extended overflow. With readers excluded, reserve the destination, copy 120 B, verify the copy, update B's owner reference and invalidate cached addresses before releasing its old half. Preserve dirty state. A failed move leaves B in place and releases the destination. A committed move preserves total free units and adds one free pair. Retry the request once, then use the existing failure or eviction policy. Avoid recursive allocation.

Test both half orientations, dirty owners, an overflow sibling at the destination, no movable candidate and a failed move. Compare identical traces with the same reserve. Report successful retries, remaining refusals, evictions, bytes copied, owner lookup cost and p95 allocation latency. Compare scanning owners with the RAM cost of a reverse lookup table before choosing one.

#### 3. Gate engine integration on the reference layout

The host handle is 8 B. At 252 pairs an ESP8266 needs to distinguish 504 half positions. A single 8-bit `PoolSlot` cannot do that. Sketch a pair index plus separate format and side bits, count the bytes for each supported window and verify that all residency and dirty states survive. Include allocator bookkeeping, cache invalidation, scratch buffers and measured stack high-water usage in the comparison. Preserve current slot limits and account for wider targets separately.

Before enabling binary residents, audit every slot reader and release path, including generation, streaming, ring shifts, rendering, physics, edits, save/reload and inspectors. Compare against packed/extended storage at equal total RAM on the same walk, turn and dig. Require matching voxel reads, frames and reloaded edits. Report resident counts, nearby evictions, recovery time and frame latency. Record host, native, WASM, firmware size and physical board results separately.

### Surface binary and sparse exceptions

**Host survey handoff.** How often can a 240 B packed or 360 B extended record become one exact 120 B record after accounting for trees, buried grass and player edits? Extend the [terrain survey](../tests/cpp/subchunk_kinds_survey.cpp) using the direct 5+3 inline and two-bit tag model from [PR #123](https://github.com/kouzerumatsukite/Minespclone/pull/123). If that PR is pending, record the exact revision used. Keep firmware, settings and saves unchanged.

#### Two modes in one half

Retain the two binary half tags. A bit inside the record selects the codec. Both modes store two **8-bit** palette entries and the existing 22 B of summaries. The current save and raw voxel paths still limit real terrain IDs to 0…15.

| Byte offsets | Ordinary binary | Surface binary |
| --- | --- | --- |
| 0…63 | One palette selector per voxel | True occupancy, one byte per XZ column |
| 64…85 | y4, y2, l3, y_summary | Same |
| 86…87 | Two IDs | Primary and secondary non-air IDs |
| 88…95 | Start of exception area | 64 surface flags, one per column |
| Remaining space including controls | 32 B from byte 88 | 24 B from byte 96 |
| Maximum overrides | 14 | 11 |

**Ordinary binary.** Keep arbitrary distributions of two solid materials. If air is present, include it in the palette. For exceptional solid IDs choose an occupied base value so the selector plane still gives exact occupancy. Without air, every column is full. Exceptions only replace one solid ID with another.

**Surface binary.** For column `z * 8 + x`, bit y of the mask indicates occupancy. A zero mask is empty. Otherwise the highest set bit selects the only position eligible for the secondary material when the column flag is set. All other occupied positions default to the primary material. Gaps are legal. Apply an exception at the requested voxel before returning a default. Derive all summaries from true occupancy.

For example, take a column of dirt topped by grass. Adding a wood block above it makes wood the highest block. With dirt and grass as the palette, store overrides for both wood and the now-buried grass. Removing wood can restore the original surface flag. Re-evaluate the column whenever its top changes. Never replace buried grass with dirt to fit the record.

#### Candidate bit layout

Store overrides in ascending voxel index, with no duplicates. Each 17-bit value contains a nine-bit index `(y << 6) | (z << 3) | x` followed by an eight-bit material ID. Pack least significant bit first from the start of the exception area. Byte 119 holds mode in bit 7 (0 ordinary, 1 surface) and count in bits 6…3. Its low three bits can belong to the last override. Use bounded byte reads and writes and preserve adjacent fields.

- Ordinary uses `14 × 17 + 5 = 243` of 256 bits. Clear the 13 unused bits at full capacity.
- Surface uses `11 × 17 + 5 = 192` of 192 bits. There is no spare bit for another flag.
- Skip the lookup for count zero. Reject oversized counts, duplicate or unsorted indices, unsupported IDs and overrides on air. Test the first and last voxels, entries straddling bytes and full lists. Use synthetic IDs through 255 for field tests only.

#### Survey and decision

1. Replay the R0 path across all nine presets and seeds 1 and 42 at 9×9/76 pairs and 12×12/212 pairs. Run in a fresh scratch directory because the survey clears local saves. Hold the total RAM budget, two-bit tags and four-pair edit reserve constant. Keep quarter allocation, implicit bedrock, relocation and visible-only caching out of this comparison.
2. Start with known air, inline uniform, exact binary, packed and extended. Compare adding surface alone, ordinary exceptions alone, then both modes with exceptions. For each candidate try eligible palette choices and minimize mismatches. For surface mode count all occupied non-top voxels different from primary, plus tops matching neither ID. For ordinary mode count IDs outside the palette. Prefer fewer overrides, then ordinary mode on ties. If no one-unit encoding fits, store the exact packed or extended record.
3. Verify all 512 IDs, vertical masks and hierarchy summaries against the edited source. Cover caves, stacked grass, trunks, leaves, digging the last block, 11/12 and 14/15 overrides, sibling integrity, failed promotion and dirty save/reload. Stage and verify any replacement before releasing the old owner. Allocation failure must preserve old data and dirty state.
4. Report exclusive tier counts by preset, packed and extended conversions separately, the override-count distribution, fallback causes, missing samples, promotion peaks and net bytes including metadata. Separate fixed-trace estimates from a live streaming replay. A smaller footprint with more missing data can be misleading.
5. For the live comparison, feed allocation outcomes back into streaming. At equal total RAM count additional exact data subchunks resident per frame, nearby misses and visible distance before and after turns. Report lookup and edit p95 separately for zero, typical and maximum overrides. Label host, espemu and board results separately and mark unrun checks. Recommend a mode only after weighing the extra coverage against lookup cost.

### Device settings and migration

Propose **Pool Budget** with Auto or a manual KiB limit under Custom. Auto sizes the pool from available memory after window allocation and device reserves. Show requested budget, actual allocated bytes, units in use and resident counts by format. Unused units remain allocated to the pool.

- For a manual limit of B bytes, the paired allocator can provide at most `2 × floor(B / 240)` units before other limits. For example, 24 KiB is 24,576 B and allows 204 units (24,480 B). Display the allocation separately from the requested limit.
- Preserve a legacy manual setting of S slots as exactly `S × 240` bytes or `2 × S` units. Keep zero as Auto. Store the exact migrated value across reboots to avoid rounding a 100-slot preference up to 24 KiB. Apply KiB increments only when the player edits the budget.
- Version the settings representation and check every reader, including the remote controls and simulator. Keep the requested budget when a device can allocate less. Compare the same actual pool bytes across devices and count metadata separately.

### Choosing a representation

Choose an exact encoding by material diversity. A lossless binary record can stay binary near the player if all consumers support it. Consider coarse data only for distant, clean cells under memory pressure. Use visibility and recent interaction to keep important terrain detailed. Keep unknown cells distinct from known air.

Promote before physics, mining or placement needs exact data. Acquire the replacement, rebuild from the authoritative source including saved edits, verify it, then switch references and release the old storage. If allocation fails, retain the original data, request a retry and defer the dependent action. Never save an approximation as an edit. Use different promotion and demotion distances plus a cooldown to avoid repeated conversions at a boundary.

**First comparison.** Run the current allocator, exact binary packing, then binary packing with coarse distant cells. Hold seed, pose, window, step budget, loading policy and total RAM constant. Compare peak memory during promotion, conversion count, missing pixels, silhouette changes, p95 frame time and recovery after a 180° turn. Keep the exact variant as the reference for deciding whether approximation adds enough reach to justify visible changes.

### Lossless cutoff storage

**Proposed survey.** Can a resident 8×8×8 subchunk describe its exact contents with one height per column, or even one height for the whole subchunk? Test the actual voxels after applying saved edits. This works at any distance without predicting terrain or consulting neighbours. Keep the [closed-edge experiment](#closed-window-edges-for-far-binary-records) separate. A hidden block replaced by a stand-in there still counts as a distinct ID here.

#### One material below air

Use local y from 0 at the bottom to 7 at the top. Pick one non-air block ID `m` for the entire subchunk. For each of the 64 XZ columns choose a height `h` in 0…8. Return `m` when `y < h` and air otherwise. The occupied mask is `(1u << h) - 1u`. A height of 5 fills layers 0 through 4 and gives mask `0x1f`.

| First exact match | Voxel encoding | Proposed pool cost in 120 B units |
| --- | --- | ---: |
| Known air | All heights 0, existing empty state | 0 |
| Uniform solid | All heights 8, one material | 0 if inline |
| Uniform cutoff | One shared height 1…7 and one material | 0 if inline |
| Column cutoff | 64 heights and one shared material | ½ if two records share a unit |
| Binary | 64 B of bits selecting two IDs | 1 |
| Packed | 128 B of indices into up to four IDs | 2 |
| Extended | 256 B of voxel bits across two planes | 3 |

Try the cheapest supported exact match. A solid stone slab with air above fits uniform cutoff. A staircase of stone fits column cutoff. A tunnel through stone can still use binary. Grass over dirt over air needs at least packed, even with a flat surface. Preserve the actual ID and its rendering and collision rules, including for glass and water. Count two solid materials separated by a height as a separate possible extension requiring a second ID.

**Column record.** Nine heights require four bits each in a fixed-width layout. Store two per byte in `z * 8 + x` order, even index in the low nibble. Reject values 9…15. The 32 B height array replaces both the voxel plane and stored vertical masks. Budget 22 B for the existing summaries (`y4`, `y2`, `l3`, `y_summary`) and 2 B for palette entries including air. That leaves 4 B in a 60 B record for flags and padding. An optional base-9 variant fits five heights in 16 bits because 9⁵ = 59,049. Thirteen groups take 26 B for 64 heights. Measure decode cost only if the extra six bytes change allocation or enable another useful field.

Two 60 B records must have independent lifetimes to realise that saving. Within a 240 B slot the reference must identify one of four positions. Charge for the selector, free lists, partially occupied units and conflicts with extended overflow halves. Until sharing works, charge a full unit for a lone record. Keep the four-slot edit reserve available.

#### Can the uniform case live in the window?

Try storing `(m << 4) | h` in the existing `slot_idx[sy]` field when the entry owns no pool storage. Stone (ID 2) at height 5 gives `0x25`, which is also a valid slot index (37). Derive masks and summaries on demand. Use the existing known-air state for height zero. Never pass an inline value to a pool accessor or release it as a slot.

The [current types](../firmware/minespclone/src/core/types.h) use all four two-bit residency values for unloaded, loading, resident empty and resident data. Dirty bits track persistence independently. On ESP8266 the 8-bit index supports 252 slots and reserves 255 as invalid. Only three other codes remain at maximum capacity. **The byte fits the contents, but the reader still needs to distinguish them from an index.** Compare these options without reducing the requested pool capacity.

- With a fixed active pool of S slots, test contiguous codes `S + (m - 1) * 8 + (h - 1)` for 15 materials and eight nonzero heights. All 120 codes fit below 255 only for S ≤ 135. Uniform solids alone need 15 codes and fit for S ≤ 240. Re-encode or invalidate references before resizing. Recheck the range for wider indices and any new allocator selectors.
- With a separate tag bitmap, charge one bit per window entry even for unknown cells. A 63×4×63 window has 15,876 entries. One contiguous bitmap costs 1,985 B before alignment, versus 15,876 B (15.5 KiB) for a byte per entry. At 120 B saved per inline record, it takes 17 simultaneous records to cover the bitmap alone. Compare against 60 B as well if column sharing works.
- If neither pays off, keep ordinary pool references and use the next exact format. Report zero extra metadata only after verifying the complete reference layout on each target.

#### Cutoff survey handoff

1. Extend the host [subchunk survey](../tests/cpp/subchunk_kinds_survey.cpp) first. Replay the same R0 path, all nine presets, seeds 1 and 42, and both 9×9/76 and 12×12/212 configurations. Hold the residency trace fixed. Count known air separately and split uniform solids from partial slabs. Report exclusive counts by preset and the fraction of exact binary candidates each cutoff form covers.
2. Compare current storage, exact binary, inline alone added to binary, column cutoff alone added to binary, and both together. Show ideal and achievable units per 100 resident data subchunks, peak live bytes, metadata, fragmentation, scratch space and conversion peaks. Keep total RAM fixed. Freed pool capacity allows more residents while the preallocated buffer stays the same size.
3. Round-trip all 512 IDs, masks and summaries. Include heights 0 and 8, mixed heights, invalid codes, slot collisions, caves, overhangs and saved edits. Exercise digging a hole, adding a second material, allocation failure, eviction of a sibling record, ring shifts and save/reload. Acquire and verify any replacement before changing ownership. On failure preserve the old data and defer the edit. Keep the save format unchanged.
4. Only prototype formats with a net benefit. Check ray and frame parity, physics, edit latency, p95 frame time and ESP8266 heap and IRAM costs. Report host estimates separately from firmware builds and board measurements.

### 16-bit inline reference draft

**Design only.** One window reference describes one 8×8×8 subchunk. It either locates pool storage or contains an entire uniform cutoff. Keep residency and dirty state independent. These references live in RAM. Save exact world contents through the existing codec.

Let S be the allocated capacity in **240 B pairs**, independent of occupancy. The [current types](../firmware/minespclone/src/core/types.h) choose index width at compile time. This proposal surveys compact indices for S < 256 and uses wide references for 256 ≤ S ≤ 8,192. Plan the window and pool together because reference width affects available pool bytes. Keep the layout fixed during streaming. Rebuild or translate references before switching widths on resize. Above 8,192 pairs choose a wider encoding or explicitly reject this layout. Never truncate a PSRAM index.

#### Wide layout and ownership

Bits 15…13 select the format. For pool records, bits 12…0 hold a zero-based pair index below S. Offsets are relative to that pair.

| Tag | Resident representation | Byte offset | Pool charge |
| --- | --- | ---: | ---: |
| `000` | Packed or extended base, distinguished by its overflow field | 0 | 240 B or 360 B including overflow |
| `001`, `010` | Binary or surface binary, including any exceptions | 0, 120 | 120 B |
| `011`, `100`, `101`, `110` | Column or surface cutoff | 0, 60, 120, 180 | 60 B |
| `111` | Uniform cutoff including uniform solid | Inline | 0 B |

Budget any codec discriminator within the record or charge separately for it. A base owns both halves. Extended overflow owns a separate 120 B half through its existing handle. Never overlap a live half and either of its quarters. Quarter sharing still needs allocator support and independent release tests.

#### Uniform cutoff word

```text
15…13   12…11   10…8   7…0
111     00      HHH    MMMMMMMM
inline  spare   h−1    material ID
```

For one non-air material m filling every column from local y = 0 through h−1, encode `0xE000 | ((h - 1) << 8) | m`. Require 1 ≤ h ≤ 8 and a supported non-air ID in 1…255. Decode height as `1 + ((word >> 8) & 7)` and material as `word & 0xFF`. The full byte leaves space for future materials. Raw voxels, extended storage and saves still limit which IDs the engine can round-trip.

- Check residency first. Keep unknown, loading and known air distinct. Height zero uses known air, which can carry a dirty removal. Only resident data enters tag decoding.
- Reject `0xFFFF`, nonzero reserved bits in inline words, ID zero, unsupported materials and out-of-range pool indices. Never dereference or free an inline payload as a slot.
- Stone (ID 2) at height 5 gives `0xE402` and mask `0x1F`. At height 8, `0xE702` gives solid stone. Every vertical and grouped Y mask equals `(1u << h) - 1u` and `l3` is true. Return m below h and air elsewhere.
- On an edit, recheck all columns. If the subchunk stops qualifying, acquire and verify the smallest supported exact replacement before publishing. Preserve the original word and dirty state on failure. When converting back, publish the inline word before releasing old storage.

**Encoding check.** Enumerating seven tags × 8,192 pair indices and 255 non-air IDs × eight heights gives 57,344 pool references and 2,040 distinct inline words. No collisions or uses of `0xFFFF` occurred in this arithmetic check. Actual pool and material bounds further restrict legal values.

#### 8-bit inline survey handoff

Keep the compact choice open. Compare wide references, compact indices with inline disabled and the options below. The two-bit tag proposal in [PR #121](https://github.com/kouzerumatsukite/Minespclone/pull/121) could assign `00` to a base, `01` and `10` to binary halves and `11` to inline. **That leaves no selector for quarters.** Compare these layouts with quarters disabled, then repeat with a three-bit side table using the wide tag meanings.

| Compact inline byte | Height field | Non-air materials | Distinct records |
| --- | --- | ---: | ---: |
| Direct 4+4 | Low nibble stores h = 1…8 | IDs 1…15 | 120 |
| Direct 5+3 | Low three bits store h−1 | IDs 1…31 | 248 |
| Shared palette 5+3 | Low three bits store h−1 | 32 IDs via indices 0…31 | 256 |

High bits select the material or palette entry. Both 5+3 layouts use `0xFF` at height 8. Check residency and tag **before** applying the invalid-slot rule to a pool index. A 255-pair pool uses indices 0…254. Keep the palette stable for the window lifetime, charge its 32 bytes and fall back to another exact tier on a miss. Report the earlier untagged spare-code scheme separately, including its dependence on S.

| Window with four vertical entries | Index bytes alone | Index + 2-bit tags | Index + 3-bit tags | Wide references |
| --- | ---: | ---: | ---: | ---: |
| 9×9 | 324 | 405 | 446 | 648 |
| 12×12 | 576 | 720 | 792 | 1,152 |
| 33×33 | 4,356 | 5,445 | 5,990 | 8,712 |
| 63×63 | 15,876 | 19,845 | 21,830 | 31,752 |

For N entries, compact references cost `N + ceil(N × tagBits / 8)` bytes with a contiguous tag table. Wide references cost `2N`. The index-only column is a baseline. Include residency, dirty metadata, palette, padding and allocator bookkeeping separately in total RAM.

1. Replay the [cutoff survey](#cutoff-survey-handoff) across nine presets, seeds 1 and 42, on identical 9×9/76 and 12×12/212 traces. Count uniform solids and partial slabs by material. Report hits, misses, fallback tiers, peak and average occupancy, promotions and net savings at equal total RAM with the four-pair reserve.
2. Test S = 252, 255, 256, 8,192 and 8,193 with synthetic references. Cover first and last indices, both halves, all quarters, sentinel collisions, invalid payloads and width changes. Use synthetic IDs 15, 16, 31, 32 and 255 to test future coverage independently of current saves.
3. Verify all 512 reads and summaries, ring shifts, dirty save/reload and failed promotions. Measure lookup and edit latency separately from encoding counts. Report host findings before recommending a compact layout. Terrain coverage and hardware savings remain unmeasured.

## Suggested investigation order

The material survey and first pressure test are complete. The [120-byte pool implementation handoff](#120-byte-pool-implementation-handoff) now has [host ownership and relocation results](#pool-ownership-and-relocation-results). Review the reference layout and measure a representative streaming trace before device integration. The symbol explorer can help identify every reader of a pool slot. Use those results to scope adaptive storage. Prioritize flash caching if regeneration dominates measured stalls, and prototype scanline reuse in Render Lab where per-pixel comparisons are available. These are research options, with scheduling open.
