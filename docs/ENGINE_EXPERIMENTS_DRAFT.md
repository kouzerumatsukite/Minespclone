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

The remaining 32 B must cover any in-record tags, alignment and extra fields. Charge any side tables separately. Check the actual layouts in [types.h](../firmware/minespclone/types.h) and the allocation paths in [world.h](../firmware/minespclone/world.h).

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

- Track records by world coordinates across shifts. Recheck the retained strip that lost boundary protection on each moved axis. Handle both signs and deduplicate the corner on a diagonal shift. Follow each completed axis in [shiftWorldRingImpl](../firmware/minespclone/world.h), including a partial shift if saving the next outgoing strip fails.
- Keep the binary record only while the existing policy permits it and its palette covers every newly visible ID. A new ID can require reconstruction even if the resulting palette still fits two IDs. Count the rebuild and any immediate demotion.
- For a later renderer prototype, restore from authoritative terrain plus saved edits before exposing an invalid face. If restoration fails, keep that cell unavailable and retry. Preserve the old data until replacement succeeds. A one-column shift touches O(N) boundary columns per axis. Record reconstruction cost separately.

#### Survey handoff

Extend part 3 of `tests/cpp/subchunk_kinds_survey.cpp` first. Keep the original policies as controls and add a closed-edge variant for each combination of R = 1 or 2 and Unknown Air or Fog. Reuse the same resident trace, presets, seeds 1 and 42, and the 9×9 / 76-slot and 12×12 / 212-slot runs. Keep the Height result as a separate comparison. Run `./subchunk_kinds_survey policy` from an isolated working directory.

1. Reproduce the 12×12 R = 1 controls of 189 units per 100 residents under Air and 179 under Fog. Compare each variant against its matching control.
2. Report binary share, newly eligible edge residents, units per 100 residents, peak units during conversion and promotions per second. Separate former-edge rebuilds from approach, ordinary neighbour unloads and edits. Record the worst burst per shift as well as the average.
3. Include a corner, a diagonal shift, a reversal and a saved edit that exposes a third material across the old edge. Check that an unknown cell one column inside the window still follows the original policy.
4. Decide whether the saved units justify the extra rebuilds. The survey models storage on an existing trace. A later prototype should compare RGB565 frames against full records through the same shifts, measure p95 frame time and verify allocation failure recovery before enabling this in firmware.

## 4. Walk sideways from a ray hit

Trace a pixel from the camera. When it hits a voxel, try walking right along the scanline while adjacent rays still intersect that voxel. At the first miss, trace again from the camera. If that fresh trace finds a nearer voxel whose footprint extends left into pixels already painted, walk left to repair those pixels, then resume right.

**Main risk:** Intersection with the reused voxel doesn't prove it is the nearest visible hit. A thin foreground object can hide entirely inside the reused span, so an endpoint retrace and a left repair may both miss it. Start with an instrumented Render Lab or host prototype and compare each pixel to an independent HDDA ray. Only skip a ray when there is a conservative proof that its path up to the reused hit is empty; otherwise retrace. Treat transparent blocks, face/UV shading, fog and unloaded chunks as separate parity cases.

**First test:** An isolated wall, a one-pixel foreground occluder, diagonal rays and glass. Require identical normal RGB565 output for any exact variant. Report retraced rays, corrected pixels, traversal visits and time; bound repair work so a hard scene can fall back to normal tracing.

### Reuse empty-space proofs across the scanline

[Render Lab's Plane cache](../firmware/minespclone/renderer.h) already records empty cubes and checks proof revisions. Try borrowing that evidence for adjacent pixels. Use the projected voxel footprint to bound the candidate span. For each neighbor, intersect its own ray with the candidate and verify that current empty cubes cover the entire ray segment up to the entry face. A gap, stale proof, unknown cell, transparent crossing or ambiguous boundary tie sends that pixel through normal tracing.

Recompute the face, UVs, depth and fog for each accepted pixel. Preserve traversal budgets and first-unknown demand reporting. Compare against independent HDDA rays with the same scene and camera. Record the fraction of rays accepted, proof lookup cost and p95 frame time. A wall should expose the best case. Foliage, glass and a narrow foreground post should expose both overhead and incorrect reuse.

## 5. Adaptive subchunk representation

Use the results of experiment 3 to decide when changing representation helps the [view distance profiles](VIEW_DISTANCE_PRESETS.md). Keep the byte budget fixed and ask whether the player sees more continuous terrain through a walk, a quick turn and a dig.

### Pool Budget in 120-byte units

The proposal is to preallocate the voxel pool at world initialization and let the number of resident subchunks vary with their contents. Streaming, editing and eviction all draw from that allocation. Window metadata, allocator bookkeeping and scratch memory need separate RAM budgets.

The current [pool layout](../firmware/minespclone/types.h) uses 240-byte slots and 120-byte overflow halves. Use the half as the accounting unit (`POOL_UNIT_BYTES = 120`). The proposed binary record would make a half independently addressable as described in experiment 3.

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

### Allocation and edits

Keep the [existing allocator](../firmware/minespclone/world.h) organized as aligned pairs. Binary records and overflow can share a pair. Prefer filling a partly occupied pair first. A packed base needs a whole pair, and its overflow may live elsewhere. Two free halves in different pairs cannot satisfy a packed request. Track free units, free whole pairs and failed allocations due to fragmentation separately.

- **Third block ID.** A binary resident grows from one to two units. If its sibling is occupied, acquire a free pair, encode the edited data and verify it before publishing the new reference. Release the original half only after success. Peak demand can exceed the final net increase of one unit.
- **Fifth block ID.** Acquire a third unit for overflow before changing the packed record. If space runs out, preserve the previous voxels, neighboring half, dirty state and slot references. Defer the edit or report failure.
- **Fewer block IDs.** Repack when the savings justify conversion. Release overflow once all voxels fit the smaller palette. Preserve unsaved removals even when the last block becomes air.

Exercise promotion with a shared pair, scattered free halves, a full pool and repeated placement/removal across the palette thresholds. Verify both sides of each pair after eviction and save/reload. Record peak units during transitions alongside steady use.

### Device settings and migration

Propose **Pool Budget** with Auto or a manual KiB limit under Custom. Auto sizes the pool from available memory after window allocation and device reserves. Show requested budget, actual allocated bytes, units in use and resident counts by format. Unused units remain allocated to the pool.

- For a manual limit of B bytes, the paired allocator can provide at most `2 × floor(B / 240)` units before other limits. For example, 24 KiB is 24,576 B and allows 204 units (24,480 B). Display the allocation separately from the requested limit.
- Preserve a legacy manual setting of S slots as exactly `S × 240` bytes or `2 × S` units. Keep zero as Auto. Store the exact migrated value across reboots to avoid rounding a 100-slot preference up to 24 KiB. Apply KiB increments only when the player edits the budget.
- Version the settings representation and check every reader, including the remote controls and simulator. Keep the requested budget when a device can allocate less. Compare the same actual pool bytes across devices and count metadata separately.

### Choosing a representation

Choose an exact encoding by material diversity. A lossless binary record can stay binary near the player if all consumers support it. Consider coarse data only for distant, clean cells under memory pressure. Use visibility and recent interaction to keep important terrain detailed. Keep unknown cells distinct from known air.

Promote before physics, mining or placement needs exact data. Acquire the replacement, rebuild from the authoritative source including saved edits, verify it, then switch references and release the old storage. If allocation fails, retain the original data, request a retry and defer the dependent action. Never save an approximation as an edit. Use different promotion and demotion distances plus a cooldown to avoid repeated conversions at a boundary.

**First comparison.** Run the current allocator, exact binary packing, then binary packing with coarse distant cells. Hold seed, pose, window, step budget, loading policy and total RAM constant. Compare peak memory during promotion, conversion count, missing pixels, silhouette changes, p95 frame time and recovery after a 180° turn. Keep the exact variant as the reference for deciding whether approximation adds enough reach to justify visible changes.

## Suggested investigation order

Start with the material survey because it can estimate the benefit before any allocator changes. The symbol explorer can help identify every reader of a pool slot. Use those results to scope adaptive storage. Prioritize flash caching if regeneration dominates measured stalls, and prototype scanline reuse in Render Lab where per-pixel comparisons are available. These are research options, with scheduling open.
