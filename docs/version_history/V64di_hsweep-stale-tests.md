# V64di — H-Sweep history tests for native, WASM and taller worlds

**Timestamp:** 2026-12-23 09:36 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Follow-up to issue #160, which found no path for the shared H-Sweep history from #155 to return stale terrain. These tests keep that check in CI and extend it to the WASM engine and to taller worlds.

- `tests/cpp/hsweep_stale_device_test.cpp` (firmware configuration) and `tests/cpp/hsweep_stale_browser_test.cpp` (`ENGINE_BROWSER_LIMITS`, Render Lab 64-shared mode) share `tests/cpp/hsweep_stale_cache.h`. Each frame is rendered with warm history, then cold after `hsInvalidateAll()`; pixels, the first-unknown bitmap, touched slots and hole counts must match. Between frames the test edits voxels, rewrites whole subchunks (binary / inline / packed transitions), edits records that sit in the shared history (including binary records rewritten in place), unloads and streams subchunks, shifts the window, climbs above and below the terrain and toggles binary/inline storage, with 24/128 ray steps, Fog, Unknown chunks Fog, interlace and clouds. Nine worlds per height run back to back with small pools (slot reuse across evictions and worlds, no manual history clear).
- `tests/javascript/hsweep_stale_test.js` does the same on the real `engine.wasm` through the Render Lab API: turns, mining, placing, walking, teleports across the ring, a dig-and-refill loop with binary storage on, binary/inline and freeze toggles, and world switches; the history is cleared by switching the H-Sweep cache off and on.
- Both also require each cold H-Sweep frame to match Plane AoS or HDDA exactly, so a bug that warm and cold frames share (such as a wrong layer in a tall world) is caught too. Each reference differs from H-Sweep in a few known spots: Plane SoA/AoS with Unknown chunks Fog on (1–65 px at some poses, native, height 32; HDDA and H-Sweep agree there) and HDDA on a near-vertical tie in WASM (17 px in one column; Plane AoS and H-Sweep agree there). Neither difference is fixed here.
- World heights 32, 64 and 128 are each tried; on an engine without taller worlds (current main) the tests report 64/128 as not in the build and cover 32.

## Validation
- host tests, native (main `489cda1`): device and browser builds 1,089 checks each, 0 mismatches, about 7 s each.
- WASM build (main, `sh scripts/build-wasm.sh`): 2,029 checks, 0 mismatches, about 23 s.
- Draft #140 at `886d413` (tests copied in, not merged): native 2,187 checks over heights 32/64/128 and WASM 3,023 checks over 32/64/128, 0 mismatches. With main's `renderer_hsweep.h` (before #140's absolute-layer fix) the native test reports 360 mismatches at height 64 and the WASM test fails at height 128.
- Sensitivity, one hook removed at a time in a scratch copy: a no-op `hsInvalidateSlot`, a missing `subchunkStore` or `chunkBumpRevision` invalidation, or the binary tag dropped from the history key each make the native and WASM tests fail. Removing only the `poolTake` or `poolResetFree` invalidation changes nothing, as expected: every record reaches a slot through `subchunkStore` or `chunkWriteBinary`.
- espemu and hardware: not run (tests only, no firmware change).
