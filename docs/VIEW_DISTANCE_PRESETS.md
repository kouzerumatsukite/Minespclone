# Device view distance presets

Design handoff · proposed against V64bj · implementation pending

Give players one View Distance selector. Maximize the continuous terrain they can see with the pool the device can already afford. A player walking or digging still needs reliable footing. A quick turn should recover without repeatedly discarding and reloading the same terrain.

## Player contract

- Cycle Tiny → Short → Normal → Far → Extreme → Custom in either direction. Only Custom allows edits to Ray Steps, World Window, and Max Pool Slots. Show resolved values under a named preset. Skip locked rows in navigation. On OLED, use a compact summary or a details page.
- First entry into Custom copies the last applied profile, including the device window cap and Auto pool choice. Subsequent visits restore the last Custom settings, even after reboot. Cycling through names during selection must never overwrite Custom or reallocate the running world.
- Keep the current menu locations as views of the same settings. Enforce the lock in the adjustment handlers as well as the display. Include New World horizontal size. Display units explicitly, e.g. 9×9 chunks = 72×72 blocks across. Ray steps count traversal work. Visible distance varies with direction, terrain, and residency.
- Proposed default for a fresh install is Short, subject to device measurements. Existing configurations open as Custom with their original values. Preserve a legacy 44 until the player adjusts it. From 44, right selects 64 and left selects 32. At either end wrap like the existing device control.

## Candidate targets

| Preset | Ray steps | Target XZ chunks | ESP8266 cap applied | ESP32 cap applied | Pool | Load order |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| Tiny | 32 | 5×5 | 5×5 | 5×5 | Auto | Nearby |
| Short | 64 | 9×9 | 9×9 | 9×9 | Auto | View |
| Normal | 128 | 17×17 | 12×12 | 16×16 | Auto | View |
| Far | 256 | 33×33 | 12×12 | 16×16 | Auto | View |
| Extreme | 512 | 63×63 | 12×12 | 16×16 | Auto | View |
| Custom | 32/64/128/256/512 | Supported range | Runtime cap | Runtime cap | Auto or manual | User |

The names, targets, default, and loading choices are proposals. The five step values and Custom-only editing of the three controls are owner requirements. The mapping roughly doubles the horizontal radius at each tier. A 63×63 window is a Render Lab reference. Current devices need independent RAM and timing evidence before increasing their caps. With an eight-block chunk, 12×12 and 16×16 give about 48 and 64 blocks from center to a side. The last three rows can give the same horizon. Show the effective window and mark limited targets. Review redundant named tiers after measurements. Keep all five step choices in Custom.

Auto uses the existing allocator and reserves. A larger preset must never force a bigger pool. For comparisons pin the same actual slot count across runs. Report the requested cap and actual allocation separately.

## Streaming behavior

Nearby uses nearest order in every direction, including underground. View uses the existing player safety bubble, first unknown ray requests, view ordering, and view eviction. Preserve physics requests, dirty edit protection, prediction, cooldown and pre-save behavior. Keep fog independent. Proposed UI policy locks order, demand and view eviction when owned by a preset. Preserve other advanced switches. In Custom retain independent switches and explain that demand priority requires View order. Turning demand off alone still allows view ordering.

In the owner's two Render Lab captures, both use 296/300 slots and a 63×4×63 window. The forward wedge has 257 data subchunks and 39 extra slots, the nearby cluster has 271 and 25. Both show Ray demand enabled. View order and Unknown as fog both change. Reproduce with fog fixed before attributing differences to scheduling. The inspector's first-unknown count measures distinct subchunks, not affected pixels.

## Applying a profile

Use one resolver shared by the menu, configuration load, New World and Continue. Inputs are the chosen preset, saved Custom values, runtime capabilities and any active world constraints. Return requested and effective values, the limiting reason, and which changes need a world reload. Preserve requested values across a temporary RAM downgrade.

Apply validated ray and loading changes at a safe frame boundary. Stage pool and window changes for world initialization. Show pending changes. Continue currently restores the saved window. For the first release, respect that width on Continue and label it as saved. Apply the chosen width to new worlds. Treat resizing existing saves as separate work until coordinate and metadata compatibility are demonstrated. Allocation failures must leave a usable configuration with the actual capacity reported. Never discard unsaved edits to switch profiles.

## Work packets

Assign one packet at a time per agent. Read AGENTS.md and docs/MAP.md at the checked-out revision. Firmware paths below are relative to firmware/minespclone/. Search by symbol because the refactor can move files. Return the files changed, assumptions, evidence, and pending checks. Report host, WASM, firmware build and physical device results separately.

### A · Resolve profiles

Start here. Own the preset table and a small pure resolver beside engine_config.h. Read types.h for activeMaxColsXZ, activeMaxPoolSlots and MAX_MANUAL_POOL. Use a type wide enough for 512 throughout the resolver. Publish the input/output contract and the lock rules for B–E. Avoid allocations.

Done when all six choices resolve deterministically for both device caps and the simulator RAM profiles, including a saved window and a low-memory fallback. No menu or storage writes in the resolver.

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

## Separate experiments

Consider pixel-weighted requests only if first-unknown scheduling leaves visible holes. Measure the cost of a bounded sample before adding RAM per cell. Treat larger device windows, sparse metadata, independent fog distance and live resizing as separate proposals. Each needs its own evidence and review.
