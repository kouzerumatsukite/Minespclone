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

## 4. Walk sideways from a ray hit

Trace a pixel from the camera. When it hits a voxel, try walking right along the scanline while adjacent rays still intersect that voxel. At the first miss, trace again from the camera. If that fresh trace finds a nearer voxel whose footprint extends left into pixels already painted, walk left to repair those pixels, then resume right.

**Main risk:** Intersection with the reused voxel doesn't prove it is the nearest visible hit. A thin foreground object can hide entirely inside the reused span, so an endpoint retrace and a left repair may both miss it. Start with an instrumented Render Lab or host prototype and compare each pixel to an independent HDDA ray. Only skip a ray when there is a conservative proof that its path up to the reused hit is empty; otherwise retrace. Treat transparent blocks, face/UV shading, fog and unloaded chunks as separate parity cases.

**First test:** An isolated wall, a one-pixel foreground occluder, diagonal rays and glass. Require identical normal RGB565 output for any exact variant. Report retraced rays, corrected pixels, traversal visits and time; bound repair work so a hard scene can fall back to normal tracing.

### Reuse empty-space proofs across the scanline

[Render Lab's Plane cache](../firmware/minespclone/renderer.h) already records empty cubes and checks proof revisions. Try borrowing that evidence for adjacent pixels. Use the projected voxel footprint to bound the candidate span. For each neighbor, intersect its own ray with the candidate and verify that current empty cubes cover the entire ray segment up to the entry face. A gap, stale proof, unknown cell, transparent crossing or ambiguous boundary tie sends that pixel through normal tracing.

Recompute the face, UVs, depth and fog for each accepted pixel. Preserve traversal budgets and first-unknown demand reporting. Compare against independent HDDA rays with the same scene and camera. Record the fraction of rays accepted, proof lookup cost and p95 frame time. A wall should expose the best case. Foliage, glass and a narrow foreground post should expose both overhead and incorrect reuse.

## 5. Adaptive subchunk representation

Use the results of experiment 3 to decide when changing representation helps the [view distance profiles](VIEW_DISTANCE_PRESETS.md). Keep the byte budget fixed and ask whether the player sees more continuous terrain through a walk, a quick turn and a dig.

| Representation | Pool bytes per resident | Eligibility |
| --- | ---: | --- |
| Known air | 0 | Confirmed empty, tracked in window metadata |
| Binary, proposed | 120 | Exact data for up to two materials |
| Packed | 240 | Existing palette representation |
| Extended | 360 | Existing record plus overflow half |
| Coarse, experimental | Target ≤120 | Distant visual approximation only |

Choose an exact encoding by material diversity. A lossless binary record can stay binary near the player if all consumers support it. Consider coarse data only for distant, clean cells under memory pressure. Use visibility and recent interaction to keep important terrain detailed. Keep unknown cells distinct from known air.

Promote before physics, mining or placement needs exact data. Acquire the replacement, rebuild from the authoritative source including saved edits, verify it, then switch references and release the old storage. If allocation fails, retain the original data, request a retry and defer the dependent action. Never save an approximation as an edit. Use different promotion and demotion distances plus a cooldown to avoid repeated conversions at a boundary.

**First comparison.** Run the current allocator, exact binary packing, then binary packing with coarse distant cells. Hold seed, pose, window, step budget, loading policy and total RAM constant. Compare peak memory during promotion, conversion count, missing pixels, silhouette changes, p95 frame time and recovery after a 180° turn. Keep the exact variant as the reference for deciding whether approximation adds enough reach to justify visible changes.

## Suggested investigation order

Start with the material survey because it can estimate the benefit before any allocator changes. The symbol explorer can help identify every reader of a pool slot. Use those results to scope adaptive storage. Prioritize flash caching if regeneration dominates measured stalls, and prototype scanline reuse in Render Lab where per-pixel comparisons are available. These are research options, with scheduling open.
