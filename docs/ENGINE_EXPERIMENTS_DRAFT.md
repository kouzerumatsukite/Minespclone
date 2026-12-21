# Engine experiments (draft)

Captured 2026-12-21 19:26 WITA (UTC+08:00). Brainstorm only: no implementation, priority, or roadmap commitment.

## 1. Flash-backed chunk cache in spare OTA space

Try storing chunk records in flash that would otherwise be reserved for OTA, then reading through a PROGMEM-style mapped path where the target can map that region. The hypothesis is that lookup plus copy/decode beats both regeneration and LittleFS. PROGMEM itself does not reserve a writable region or make arbitrary flash offsets directly addressable. Compare mapped reads with the platform's raw flash-read API if mapping is unavailable.

Start with a disposable, read-through cache for generated chunks, not the only copy of edits. Require a dedicated, explicitly reserved region for the exact flash/boot layout. Never write to a merely inactive OTA slot while OTA or rollback still owns it; refuse the experiment if ownership is unclear. Validate seed, generator version, coordinates and record integrity before use; interrupted writes or cache misses should fall back to the normal path. Leave boot, calibration and filesystem regions alone.

**First test:** Same chunks, same hardware and flash clock. Compare cold/warm p50 and p95 load latency, heap peaks, flash erase/write cost and interrupted-write recovery against generation and LittleFS. Include lookup and decode in every timing.

## 2. Python symbol dependency explorer

Extend the existing [code map](MAP.md) with a Python tool that indexes functions and variables and answers both “what does this symbol use?” and “what uses it?”. Include globals and locals, declarations and definitions, function calls and variable reads/writes. Identify symbols by qualified name and source location rather than spelling alone.

Start with Clang's AST for one real build configuration, using the actual include paths and defines; keep build/target provenance when combining results. Report function-pointer calls, macros, excluded conditional branches and other unresolved edges explicitly rather than implying the graph is complete. Export JSON plus a small text query for forward and reverse edges.

**First test:** A fixture with overloaded functions, shadowed locals, a shared global, one indirect call and a compile-time switch. Check both directions and compare the index of one actual engine symbol against the source.

## 3. Cheaper far subchunks

Explore making distant render-only subchunks cost half a slot. The current 2-bit voxel plane alone needs 128 B for 8×8×8 voxels. Our allocator's half-slot is 120 B; the existing packed record already costs a full 240 B slot with palette and traversal summaries (complex chunks use 360 B). Two bits per voxel is therefore not enough by itself to hit the half-slot target.

Compare two candidates: lossless encoding with a strict size cap and a normal-slot fallback, versus a coarse render-only representation (e.g. 4×4×4 cells or occupancy/material summaries). Count headers, indexes and any retained masks in the 120 B budget. A coarse representation must not answer collision, mining or edits; upgrade to full resolution as chunks approach the player. Check silhouette pops, holes and thin features when changing tiers.

**First test:** Report the fraction fitting in 120 B and actual pool savings on the same seeds, then run a fixed walk/turn/dig replay and measure frame time, loads/evictions and image differences versus full resolution.

## 4. Walk sideways from a ray hit

Trace a pixel from the camera. When it hits a voxel, try walking right along the scanline while adjacent rays still intersect that voxel. At the first miss, trace again from the camera. If that fresh trace finds a nearer voxel whose footprint extends left into pixels already painted, walk left to repair those pixels, then resume right.

**Main risk:** Intersection with the reused voxel doesn't prove it is the nearest visible hit. A thin foreground object can hide entirely inside the reused span, so an endpoint retrace and a left repair may both miss it. Start with an instrumented Render Lab or host prototype and compare each pixel to an independent HDDA ray. Only skip a ray when there is a conservative proof that its path up to the reused hit is empty; otherwise retrace. Treat transparent blocks, face/UV shading, fog and unloaded chunks as separate parity cases.

**First test:** An isolated wall, a one-pixel foreground occluder, diagonal rays and glass. Require identical normal RGB565 output for any exact variant. Report retraced rays, corrected pixels, traversal visits and time; bound repair work so a hard scene can fall back to normal tracing.

## 5. Open
