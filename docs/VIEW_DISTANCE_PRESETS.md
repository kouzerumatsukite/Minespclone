# Device view distance presets

Design handoff · proposed against V64bj · implementation in progress

## Implementation status

The device selector, shared resolver, Custom settings and EEPROM extension are
implemented. New World and Engine Settings share the selector. Render and
Chunk Loading retain their individual controls in Custom. Named profiles own
load order, ray demand and view eviction. Other loading switches remain
independent.

The checked-out main at `ea7720e` contains the 16-lane Plane change. It does
not contain the wide-window allocation, coordinate widening or long-ray device
handoff described in packets B, D, G and H. The current device engine still
limits rays to 255 and statically allocates metadata for at most 12 or 16
columns. The resolver exposes the requested targets and applies the available
limits. Far and Extreme therefore retain their requested values for a future
capable build. Normal can also be constrained. Full wide-window validation
awaits the engine handoff.

EEPROM bytes `sizeof(EngineConfig)+26` through `+33` hold a marker, preset
identity, Custom validity, 16-bit Custom steps, Custom width, pool cap and
the three loading switches. The legacy structure and offsets through +25
remain unchanged. A missing or invalid extension migrates the legacy values
to Custom, preserving nonstandard steps. World metadata and region formats
are unchanged. Continue uses the saved window and logs the active allocation.

The pool shown in the menu is an estimate based on available heap and the
engine limit. Actual allocation may be smaller because of fragmentation or
transient allocations. World startup logs active and allocated slots. A
minimum allocation failure follows the existing world-start failure path.

### Host benchmark

`tools/view_distance_bench.cpp` runs a fixed seed (1), terrain preset 0,
HDDA, fog on, interlace off and a 96-slot cap. It warms up for 24 frames,
adds a ridge, walks across window boundaries, turns 180 degrees, and
constructs an enclosed passage. Run it from an isolated directory because
it replaces `./saves`. Build with `g++ -std=c++17 -O2 -I. tools/view_distance_bench.cpp -o view-bench -lm`.
For comparison, build the same source with the original revision's root as
the include path. Define `ENGINE_BROWSER_LIMITS` and pass `--quick` to
exercise the browser engine's wider windows and ray budgets.

On Windows with GCC 16.2, the 24 device-limit host cases matched main at
`ea7720e` in framebuffer hashes, holes, first-unknown peaks, loads,
evictions and shifts. The single-run median frame-time ratio was 0.97.
Timing varied between runs and does not establish a speed improvement.
At 9×9 and 64 steps, Nearby recorded 135,923 holes and 111 evictions,
while View recorded 44,348 holes and 136 evictions. Turn fill was
1,280 ms and 400 ms respectively on the simulated clock.

| Browser host width / steps | Grid arrays | Pool | Median / p95 frame |
| --- | ---: | ---: | ---: |
| 17 / 128 | 59,537 B | 23,040 B | 6.20 / 9.00 ms |
| 33 / 256 | 59,537 B | 23,040 B | 6.27 / 9.47 ms |
| 63 / 512 | 59,537 B | 23,040 B | 8.06 / 11.12 ms |

The grid allocation remains static in this engine. These figures exclude
other state and stack use. Browser-limit host measurements do not establish
device support. Step-limit versus boundary exits, stack high-water marks,
IRAM, heap fragmentation and physical display timing remain to be measured.

Give players one View Distance selector. Maximize the continuous terrain they can see with the pool the device can already afford. A player walking or digging still needs reliable footing. A quick turn should recover without repeatedly discarding and reloading the same terrain.

## Player contract

- Cycle Tiny → Short → Normal → Far → Extreme → Custom in either direction. Only Custom allows edits to Ray Steps, World Window, and Max Pool Slots. Show resolved values under a named preset. Skip locked rows in navigation. On OLED, use a compact summary or a details page.
- First entry into Custom copies the last applied profile, including the accepted width and Auto pool choice. Subsequent visits restore the last Custom settings, even after reboot. Cycling through names during selection must never overwrite Custom or reallocate the running world.
- Keep the current menu locations as views of the same settings. Enforce the lock in the adjustment handlers as well as the display. Include New World horizontal size. Display units explicitly, e.g. 9×9 chunks = 72×72 blocks across. Ray steps count traversal work. Visible distance varies with direction, terrain, and residency.
- Proposed default for a fresh install is Short, subject to device measurements. Existing configurations open as Custom with their original values. Preserve a legacy 44 until the player adjusts it. From 44, right selects 64 and left selects 32. At either end wrap like the existing device control.

## Candidate targets

| Preset | Ray steps | Requested XZ chunks | Pool | Load order |
| --- | ---: | ---: | --- | --- |
| Tiny | 32 | 5×5 | Auto | Nearby |
| Short | 64 | 9×9 | Auto | View |
| Normal | 128 | 17×17 | Auto | View |
| Far | 256 | 33×33 | Auto | View |
| Extreme | 512 | 63×63 | Auto | View |
| Custom | 32/64/128/256/512 | User choice | Auto or manual | User choice |

Offer the same targets across devices. The owner wants five step choices, Custom-only edits to the three controls, and a path to larger windows as memory allows. Preset names, exact widths, default, and loading choices are proposals. Preserve the user's requested tier. Explain a constraint before offering a lower setting. Avoid assigning permanent tier limits by chip name.

The mapping roughly doubles the horizontal radius at each tier. Each column spans eight blocks. From the center of a square window the distance to a side is about 4N blocks for N columns. A diagonal ray, a ray through open air and a ray behind a hill can reach different distances. A larger step budget helps when rays exhaust their budget before reaching terrain or the window edge.

V64bj builds currently allocate up to 12×12 on ESP8266 and 16×16 on standard ESP32. Render Lab's 63×63 mode provides a reference for wide coordinates. Device support also depends on addressing, renderer safety, memory and time per frame. The [RAM budget](#ram-budget) and [allocation proposal](#allocation-and-psram-proposal) describe how to evaluate larger targets.

## Streaming behavior

Nearby uses nearest order in every direction, including underground. View uses the existing player safety bubble, first unknown ray requests, view ordering, and view eviction. Preserve physics requests, dirty edit protection, prediction, cooldown and pre-save behavior. Keep fog independent. Proposed UI policy locks order, demand and view eviction when owned by a preset. Preserve other advanced switches. In Custom retain independent switches and explain that demand priority requires View order. Turning demand off alone still allows view ordering.

In the owner's two Render Lab captures, both use 296/300 slots and a 63×4×63 window. The forward wedge has 257 data subchunks and 39 extra slots, the nearby cluster has 271 and 25. Both show Ray demand enabled. View order and Unknown as fog both change. Reproduce with fog fixed before attributing differences to scheduling. The inspector's first-unknown count measures distinct subchunks, not affected pixels.

## Applying a profile

Use one resolver shared by the menu, configuration load, New World and Continue. Inputs are the chosen preset, saved Custom values, runtime capabilities and any active world constraints. Return requested and effective values, the limiting reason, and which changes need a world reload. Preserve requested values across a temporary RAM downgrade.

Apply validated ray and loading changes at a safe frame boundary. Stage pool and window changes for world initialization. Show pending changes. Continue currently restores the saved window. For the first release, respect that width on Continue and label it as saved. Apply the chosen width to new worlds. Treat resizing existing saves as separate work until coordinate and metadata compatibility are demonstrated. Allocation failures must leave a usable configuration with the actual capacity reported. Never discard unsaved edits to switch profiles.

## RAM budget

These are source estimates for V64bj at [e379b6f](https://github.com/kouzerumatsukite/Minespclone/tree/e379b6f1880aab282e5230402f6ced5459ba5745). Use 1 KiB = 1024 bytes. Count three things separately when choosing a profile.

1. **Window metadata** tracks which cells exist, even when they have no voxel storage.
2. **Voxel storage** holds loaded data. Known air needs only metadata. Complex subchunks can consume an extra half slot.
3. **Working memory** covers streaming scratch space, rendering, stacks, transient allocations, and the rest of the running firmware.

### Window metadata

Let N be the allocated side in columns, C = N², and I the width in bytes of a pool index. Each column contains four 8×8×8 subchunks. The ESP8266 layout uses I = 1 and the standard ESP32 layout uses I = 2. Recalculate if the index format changes.

| Array | Bytes for the entire window | Source |
| --- | ---: | --- |
| `world_cols` | (2 + 4I) × C | [ChunkColumn and PoolSlot](../firmware/minespclone/types.h) |
| `world_fail` | C | [World grid and failures](../firmware/minespclone/world.h) |
| `res_col_sum` | 2C | [ResColumnSummary](../firmware/minespclone/residency.h) |
| `res_first_unknown` | ceil(C / 2) | One bit per subchunk |
| `res_evicted` | 3 × ceil(C / 2) | Three eviction bitmaps |
| `StreamOrder::cone` | C extra during streaming | Local scratch in [world.h](../firmware/minespclone/world.h) |

Persistent array bytes = **(5 + 4I) × C + 4 × ceil(C / 2)**. Round each bitmap independently. This works out to 11 bytes per ESP8266 column or 15 per ESP32 column, plus two bytes per whole window when N is odd.

| Allocated XZ | Width in blocks | ESP8266 layout (B) | ESP32 layout (B) | Extra cone (B) |
| --- | ---: | ---: | ---: | ---: |
| 5×5 | 40 | 277 | 377 | 25 |
| 9×9 | 72 | 893 | 1217 | 81 |
| 12×12 | 96 | 1584 | 2160 | 144 |
| 16×16 | 128 | 2816 | 3840 | 256 |
| 17×17 | 136 | 3181 | 4337 | 289 |
| 24×24 | 192 | 6336 | 8640 | 576 |
| 31×31 | 248 | 10573 | 14417 | 961 |
| 33×33 | 264 | 11981 | 16337 | 1089 |
| 63×63 | 504 | 43661 | 59537 | 3969 |

V64bj sizes these arrays by **MAX_COLS_XZ** at compile time. Selecting 5×5 on a standard 16×16 ESP32 build still reserves 3840 bytes for the persistent arrays. The smaller rows show possible savings from runtime allocation. The larger rows project costs beyond current build limits. The cone column covers only the array inside the local StreamOrder object. Check stack high-water marks on each port.

### Pool and combined costs

A pool slot occupies 240 bytes (two 120-byte halves). Budget against allocated capacity, which can exceed the active slot count after a resize. For a fixed pool of S slots, add 240 × S to the persistent array total.

| ESP32 layout, KiB | 100 slots | 300 slots | 512 slots | 1024 slots |
| --- | ---: | ---: | ---: | ---: |
| 17×17 | 27.67 | 74.55 | 124.24 | 244.24 |
| 33×33 | 39.39 | 86.27 | 135.95 | 255.95 |
| 63×63 | 81.58 | 128.45 | 178.14 | 298.14 |

Example from the inspector at 63×63 with 300 allocated slots and 296 in use, projected onto the ESP32 layout. The arrays occupy 59,537 B and the pool occupies 72,000 B. Together they require **131,537 B (128.45 KiB)**. Add 3969 B if the current cone is live. The 39 split slots shown in one capture already count toward pool use.

These subtotals exclude per-slot bookkeeping (allocation bitmaps, physics ticks, recent visibility), scalar state, padding, allocator overhead, renderer caches, stacks beyond the cone, display buffers, networking and save operations. The current manual setting tops out at 252. Larger examples model allocator capacity or Render Lab scenarios. The ESP32 pool ceiling is currently 1024 and ESP8266 is 252. Track these separately from window width.

### Choosing the next experiment

| Target | Change in persistent arrays | What to measure first |
| --- | ---: | --- |
| ESP8266, 12 → 17 | +1597 B | Can the extra reach justify about seven slots of memory under Wi-Fi and OLED pressure? |
| ESP32 internal SRAM, 16 → 33 | +12,497 B | Compare 31 and 33 to isolate the cost of widening renderer coordinates. Check free internal heap during saves. |
| ESP32 with PSRAM, 16 → 63 | +55,697 B | Compare external memory placements, turn recovery and worst frame times at the same pool size. |

Growing 16 → 63 multiplies the column count by 15.5. Profile scans in streamOrderPrepare, candidate selection, eviction and ring shifts. A fixed pool bounds voxel storage while the cost of scanning a dense grid still grows with area.

## Allocation and PSRAM proposal

1. **Plan before applying.** Check renderer coordinate range, step width, saved-world constraints and the target's actual memory facilities. Compute sizes with checked arithmetic. Budget internal and external memory separately, including the largest contiguous allocation in each. Count static arrays already included in the running image only once.
2. **Preserve headroom.** Follow resetPoolAndGrid. V64bj reserves 9728 B on ESP8266 or 36,864 B on ESP32 for pool allocation, plus the display hook. Streaming pressure begins at 8192 B or 32,768 B respectively. Recheck these constants on the chosen port. Protect internal headroom even if the allocator reports a combined heap.
3. **Size the pool.** For four layers, worldPoolWindowLimit permits up to 6C + 4 slots including four edit reserves. Apply the platform limit, manual cap if any, and the usable allocation budget. The allocator uses 16 slots as a minimum for recovery. Establish playable capacity from measurements of missing terrain and churn.
4. **Commit safely.** Allocate and initialize candidate metadata, scratch and pool before switching state. Include the peak cost of simultaneous old and new buffers. Reuse compatible allocations. If a safe transition needs a reload, show that requirement. On failure release partial allocations, preserve the current world and settings, and offer the largest feasible lower target with the reason. Protect dirty edits and retry state.
5. **Report actual values.** Show requested and active width, allocated and usable slots, memory placement and the reason for any mismatch. Keep the stored request available for a later boot with different resources.

### ESP32 placement options

| Variant | Internal SRAM | External PSRAM | Decision criterion |
| --- | --- | --- | --- |
| Baseline | Grid, pool, renderer, scratch | None | Establish frame time and internal heap headroom. |
| Metadata first | Pool, frame-critical state, small scratch | Start with summaries and failure flags, then compare grid and bitmaps separately | Measure repeated ray and streaming lookups. |
| Pool first | Grid, renderer, physics state | Contiguous voxel pool | Measure random voxel access, saves and contention with rendering. |
| Hybrid experiment | Frequently accessed nearby data and fast lookup state | Distant terrain and larger tables | Consider only if measured gains justify migration and consistency work. |

Detect initialized, allocatable PSRAM through each port's supported allocator. A board label such as 4 or 8 MiB gives installed capacity. Record usable mapped bytes, free bytes and largest block at runtime. Keep the internal-only path for missing, disabled, fragmented or exhausted PSRAM. Verify memory access rules during flash writes, cache-disabled sections and DMA on the selected platform. Keep interrupt-critical state and buffers requiring internal memory in SRAM. A split pool also needs stable slot identities across moves, including half slots, dirty edits and physics references.

## Work packets

Start by capturing F's baseline. Agree on A's resolver contract. Coordinate B with C on storage, then integrate D and E. For larger windows, G owns the grid allocation changes after D and H owns the coordinate changes after B. Require both before enabling 33×33 or larger on device. I evaluates optional PSRAM placement after G. Repeat F for each candidate build.

Assign one packet at a time per agent. Read AGENTS.md and docs/MAP.md at the checked-out revision. Firmware paths below are relative to firmware/minespclone/. Search by symbol because the refactor can move files. Return the files changed, assumptions, evidence, and pending checks. Report host, WASM, firmware build and physical device results separately.

### A · Resolve profiles

Start here. Own the preset table and a small pure resolver beside engine_config.h. Read types.h for activeMaxColsXZ, activeMaxPoolSlots and MAX_MANUAL_POOL. Use a type wide enough for 512 throughout the resolver. Publish the input/output contract and the lock rules for B–E. Avoid allocations.

Done when all six choices resolve deterministically for both device caps and the simulator RAM profiles, including a saved window, low-memory fallback and a capable ESP32 profile above 16×16. No menu or storage writes in the resolver.

### B · Make long rays safe

Can start alongside A. Own types.h ray width and renderer.h traversal. Audit every max_ray_steps consumer, intermediate cast, fixed-point distance and counter in HDDA, Vertical Sweep and both Plane layouts. Device RayStepCount is currently eight bits. Browser long-ray guards are a reference. Keep browser limits independent. Check blendSkyFog because it uses the step budget as a distance proxy. Coordinate storage layout with C before landing a width change.

Done when 255, 256 and 512 survive the device path without wrapping, traversal terminates at world boundaries, and old budgets retain rendering behavior. Exercise long rays in a sufficiently wide host scene and check firmware size and frame cost.

### C · Persist choices safely

After A and B agree on representation. Own configuration serialization, defaults and migration. Trace saveConfig and its reader, EEPROM offsets, and other writers. Keep the legacy layout explicit. Store preset identity and the last Custom values independently. Handle absent or invalid data and existing non-power-of-two values. Do not infer preset identity from matching numbers.

Done when legacy settings, first Custom entry, switching away and back, reboot, and a simulator RAM change preserve intended values without corrupting adjacent settings or world saves.

### D · Apply the profile and loading policy

After A, integrate with B and C. Own world.h and residency.h. Trace resetPoolAndGrid, worldPoolWindowLimit, meta.cols_xz, stream_order_view, streamOrderClass, RES_F_DEMAND and RES_F_EVICT_VIEW. Reuse the current priority classes. Restore or clear stale demand on transitions as appropriate. Keep the hot path within the existing memory budget.

Done when Nearby fills around the player, View favors visible terrain, and both handle turning, falling, digging, editing, low heap and Continue safely. Report effective slot count and saved-width constraints to E.

### E · Device menu

After A defines the contract, integrate with C and D. Own device_ui.h, menu_database.h, menu_tft_descriptions.h and display-specific rows as needed. Locate mvRnSteps/maRnSteps (currently 24–56 in fours with a byte cast), mvNwSize/maNwSize, mvEnPool/maEnPool and mvEnOrder/maEnOrder. Route every entry point through the shared profile. Follow the repository's before/after UI snapshot procedure.

Done when TFT, OLED and the device simulator agree on names, units, locked rows, Custom edits, wraparound, saved settings and pending changes. Review intentional snapshot differences.

### F · Compare results and tune

Capture a baseline before integration, then repeat after B–E. Use the same seed, pose, pitch, FOV, renderer, fog, pool allocation, warm-up and movement sequence. Compare Nearby and View at identical steps and width. Then vary only the steps, then only the width. Include a ridge, an enclosed cave, walking across a window boundary and a fast 180° turn.

Record continuous terrain coverage to the first unknown, first-unknown counts, missing pixels where available, recovery frames after turning, eviction churn, frame time, heap and IRAM. Distinguish rays stopped by the step budget from window exits and missing data. Report the device, build and RAM profile with each result. Use the results to choose the default and decide which named tiers are worthwhile.

### G · Allocate metadata by active window

Own world.h and residency.h allocation and indexing after D. Move the cone off the stack. Evaluate a reusable scratch buffer or a packed bit per column. Replace compile-time grid strides, clears and bitmap lengths together. Audit ring shifts, wrapped coordinates, load failure paths, prediction summaries and first-unknown tracking. Handle transitions through a single owner of the buffers.

Done when the measured allocation tracks the chosen width, odd dimensions round correctly, repeated restarts release memory, and failed allocation at each stage preserves a playable world. Compare small and large windows on the same build.

### H · Widen renderer coordinates

Own [renderer.h](../firmware/minespclone/renderer.h) after B. The device Plane cache packs eight-bit coordinates and checks that N × 8 is strictly below 256. A 31-column side fits. A 32-column side already fails that assertion. Inspect PlaneCacheWord, PLANE_COORD_BITS, PlaneResume, lane coordinates and boundary sentinels. Compare the browser's wider representation with a compact device layout. Include renderer RAM and IRAM deltas outside the grid estimates.

Done when 31, 32, 33 and 63 columns have explicit supported or rejected outcomes, supported paths preserve positive and negative world positions across ring shifts, and all renderer modes agree on edge hits. Check 256 and 512 steps independently of coordinate width.

### I · Evaluate optional PSRAM

Own platform memory hooks after G. Start with one supported ESP32 port. Document which ports expose working PSRAM, report memory by region, and compare the placement options above with identical terrain and pool capacity. Exercise boot without PSRAM, allocation failure, rapid turning and saving while streaming.

Done when the internal-only path still works, external allocation failures recover, and measurements identify the best placement for each board evaluated. Treat hot/cold migration as follow-up work.

## Recording a decision

For each build, record the revision, port, board, clocks, Wi-Fi and display modes, PSRAM configuration, seed and camera path. Compare a fixed pool first and then Auto. Capture the following for the baseline and each candidate.

| Evidence | Record |
| --- | --- |
| Configuration | Requested and active width, step budget, renderer, actual allocated and active slots, placement |
| Memory | Static RAM and IRAM from the build, minimum free heap and largest block per region, peak resize cost, stack headroom |
| Quality | Distance to first unknown, missing pixels, distinct missing cells, recovery frames after a turn, loads and evictions per second |
| Speed | Median and 95th percentile frame time, worst frame during a shift or save, streaming tick duration |
| Outcome | Highest usable tier observed, constraint, reproduction steps and evidence level |

Prefer the smallest step budget that reaches the chosen window reliably. Promote a larger window when it improves visible coverage at equal pool size and retains acceptable turning, save behavior and frame time. Report regressions and unresolved tradeoffs alongside gains. Hardware measurements and final default choices are pending.

## Separate experiments

Consider pixel-weighted requests only if first-unknown scheduling leaves visible holes. Measure the cost of a bounded sample before adding RAM per cell. Evaluate sparse metadata if the dense grid dominates memory or scan time. Independent fog distance and live resizing remain separate proposals. Each needs its own evidence and review.
