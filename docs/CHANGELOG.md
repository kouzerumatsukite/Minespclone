# V59 final

See [V59_FINAL.md](V59_FINAL.md) for current usage, transport specification, diagnostic semantics and validation. The remainder of this README is historical.

# V59m — Inspector wheel controls

Wheel over either 3D renderer zooms by 1.2× per event, bounded to 25–10000% of fit scale. Wheel over the 2D slice changes the selected axis index by one, clamped to its bounds. Show slice & highlight is before fullscreen. Zoom remains centered on the volume; no camera pan added. Browser-only change.

## V59k — Regional zoom and rectangular selection

- Right-button drag always selects; left click selects one chunk, left drag follows the selected mode, middle drag pans. Context menu suppressed over map.
- Rectangular selection clamps to 16×16 chunks from the drag origin; both inspectors cover the entire selection (up to 128×32×128 voxels).
- Main map zoom range 0.125–100 CSS pixels per chunk. Below 12 pixels per chunk, a cached, sampled generator-field raster (up to 256×256 samples) replaces voxel rendering. Terrain becomes climate/water classification, elevation and river views sample their underlying fields, noise samples the selected field; detailed cave/compression modes fall back to climate/water with an explicit notice. Exact histogram unavailable at atlas scale. Hover does not generate chunks at atlas scale; locked selection remains detailed.
- Native firmware and WASM unchanged. Large selections and detailed terrain generation can still be slow; visual browser performance not measured.
- `node map_ui_test.js` verifies right-drag cap, full-size slices, zoom LOD and no new chunk generation when hovering in atlas mode using real WASM and a simulated DOM.

# Minespclone V59j — Map interaction and raster cache

Browser-only update. Firmware, WASM, generator version 7, storage and codec are unchanged from V59i.

- Preview canvases above all inspector controls; sticky preview area on desktop, normal flow on mobile.
- Scroll mode: left drag pans. Select mode: left drag selects an inclusive rectangle. Middle drag pans in either mode. Left click selects a single chunk (click the same locked chunk to unlock). Clear selection resets the lock.
- The entire selected rectangle is outlined. For bounded CPU work, both preview canvases show at most the first 4×4 horizontal chunks (up to 32×32×32 voxels); inspector text explicitly reports truncation. Compression/material statistics are for the anchor chunk, not aggregate selection. The visible map histogram still covers the viewport.
- Map raster is composed at one pixel per voxel and reused with a single scaled drawImage call per ordinary interaction frame. Panning/zooming temporarily reuses the old raster and may expose blank edges; a settled viewport rebuilds the image and histogram. Newly explored areas and changed display fields can still be expensive. Raw chunk cache increased to 32768, surface cache to 8192 (browser RAM only).
- Hover does not rebuild the raster or histogram; heavy inspector work is keyed by selected chunk/area and layer.
- Tests: node --check map.js; node map_ui_test.js (mock DOM/canvas with real WASM; interaction and redraw accounting, not visual validation); node test.js (renderer/storage regression). Real browser layout, mouse interaction, and measured frame rate not verified.

# Minespclone V59i — Geography and volumetric inspection

Generator version 7. See the retained V59h notes below for earlier behavior.

- Mixed desert boundaries use warped climate coordinates, two scales of detail and a coastal aridity penalty. River-adjacent low ground can become grass instead of sand. Biomes remain categorical; the desert suitability view displays the continuous underlying field.
- Mixed river availability adds up to 32 signed-noise units using a continentalness-based coastal influence proxy, not physical distance or hydrology. Standalone Riverlands is unchanged.
- Map modes: underground air at world Y, cavity projection across inclusive Y range, selected noise field at world Y. The local inspector supports X/Y/Z slices of a subchunk or a full 8×32×8 column. Drag the canvas preview to orbit; use zoom, cutaway and Highlight slice. The 3D canvas uses exposed voxel faces, not WebGL.
- Fields are exported from C++ WASM; 2D fields repeat along Y. Raw suitability/diagnostic fields can be viewed for legacy versions, even when not used by those generators.
- Tests: native and compact pool, WASM test.js, generation_test.js (9 presets × 1024 subchunks), map_stats_test.js (4096 chunks), cross_version_test.js (9408 exact previous-version subchunks and saved-world frames), refinement_test.js (5417 actual cave voxels and coastal availability checks). Results in refinement_results.json and generation_results.json. JavaScript syntax checked; Chromium timed out; physical firmware compilation not tested. Large underground maps may be slow.
- The generator, renderer, codec and storage are not decoupled yet; V60 remains the refactoring milestone.

## Previous release notes

# Minespclone V59h — Coastlines and regional rivers

Generator version 6. Fixed height 32 blocks, 8×8×8 subchunks. Firmware entry: `main/main.ino`. Browser laboratory uses the prebuilt `engine.wasm` from this archive. Do not mix JS and WASM across versions.

## Run

`python3 -m http.server 8000` (Windows: `py -m http.server 8000`) in the extracted folder. Open `http://localhost:8000/map.html` or `/simulator.html`. Select the terrain and decimal uint32 seed; randomization chooses the latest generator. Simulator reset replaces the browser laboratory save. Map inspection is procedural, not a view of player edits. The firmware `/admin` accepts a decimal seed for new slots; continuing restores the saved seed/preset/version. LCD new-world menu seed is hexadecimal; adjustment changes it by one and Select randomizes it. Use the admin page for exact arbitrary decimal entry. The pending seed is not an EEPROM preference; it persists in world metadata after creation/save.

## Generation and compatibility

Stable tagged seed derivation uses an unsigned 32-bit integer avalanche hash. Generator 0 reproduces V59/V59b and ignores the seed (normalized to zero in the laboratory). New world metadata stores generator and seed, and reads legacy 40-byte metadata; region files and 4-bit codec are unchanged. Previous releases cannot necessarily read newer metadata; back up the world and do not downgrade. V58b and earlier world saves remain unsupported. The LCD explicit New World command is destructive to the selected slot. Camera tokens now include seed and generator; old tokens are rejected.

V59d: jittered candidate cells, independent regional density field (64-block lattice), trunks 3–7 blocks, canopy radius 1–3, short connected cardinal branches. Candidate origins within a bounded neighborhood are evaluated in global order, with terrain taking precedence and wood allowed to replace leaves. Terrain height remains at most Y=29; tree tops can reach Y=31. Regional atlas samples fields at coarse resolution; click it to center the detailed map.

V59e: Desert (ID 5, sand surface and near-surface, no trees or water by default), Snowlands (ID 6, snow surface and ice at water surface, no trees). Snow=12 and Ice=13. New textures add 1,024 bytes of static atlas storage; remaining IDs 14–15 are unused. Temperature, moisture, and ruggedness fields use lattice spacing 512, 384, and 256 blocks respectively.

V59f: Ocean (ID 7, default ground 5, water 12) varies seabed and islands using continentalness at a 1,024-block lattice. Ocean spawn begins above water if necessary; no boats, fluid simulation, or swimming changes.

V59g: Mixed (ID 8, default ground 11, sea 8). Continentalness smoothly blends land and ocean floor; ruggedness blends plains, hills and mountains. Existing river contours carve land toward the shared water level. Hot/dry areas become desert; cold areas become snow, with elevation cooling. Water may freeze at its surface. Trees occur only in temperate areas. Climate boundaries are material classifications, not gradual material interpolation. No physical river drainage or fluid flow, and caves do not flood. Forest density is separate from moisture; climate determines tree eligibility. Atlas classification is sampled from the actual terrain height and climate rules, not a saved-world or full-resolution voxel view.

V59h: river availability uses a separate 512-block lattice field (75% independent noise, 25% moisture), smoothstep remapping, and scales channel width and carving depth in Riverlands and Mixed. Zero availability disables river carving, but natural low terrain may still contain water. Temperate coastal sand is limited to near-water terrain with suitable local slope and a 128-block beach suitability field. The wet-neighbor search reaches 2–8 blocks along cardinal axes, with surface elevations limited to water level +2. Steep eligible shores can become rock; cold surfaces retain snow/ice without sandy subsoil. Desert remains sandy. Trees avoid beaches. These rules apply only to generator 6; legacy worlds retain their exact generation. Atlas adds River availability, Beach suitability and Shore material rule (V59h rule preview, including when inspecting legacy versions). No physical drainage, erosion or fluid simulation. The additional height queries may increase generation time on hardware.

## Validation

`sh build.sh`, `node generation_test.js`, `node terrain_test.js`, `node river_test.js`, `node test.js`, `node map_stats_test.js`. Native: `g++ -std=c++11 -O2 native_test.cpp -o native_test && ./native_test` (also with `-DENGINE_SMALL_POOL`). The new generation test checks 1,024 subchunks per available preset, repeats samples in reverse order, tests seed changes and uint32 max, material rules, exact HDDA/Plane 4/8/16/32 pixels and saved seed/version restoration. `generation_results.json` records measurements for seed 123456789 over X/Z -64..63. Reported low/high are the highest non-air voxel per column including water/trees. Tests do not establish universal geographical proportions.

Physical ESP8266/ESP32 compilation and deployment not verified. Interactive Chromium was blocked by the environment; browser JavaScript syntax is checked, not GUI behavior. Terrain is still generated synchronously and unmodified generated chunks are not persisted. The pool can run out and leave nonresident geometry absent; fresh vs reloaded frames can differ if camera height changes the working set. Sparse residency, persistent generated chunks, cooperative loading, visibility priority, and the 3D editor remain future milestones.

Earlier changes: `HISTORY_through_v59b.md`.

`node preview.js [output-folder]` creates PPM regional atlas and three real terrain patches for seed 123456789. `cross_version_test.js` compares the latest release against extracted sibling V59b–V59g folders; see usage comment.

`node geography_test.js` verifies regional availability extremes, cold shore classification, and actual water voxel reduction in selected Riverlands patches.

## V59l — Fullscreen and GPU volume preview

Browser-only update; engine.wasm and main/ are byte-identical to V59k. Open map.html through the usual HTTP server. The inspector is no longer sticky. View fullscreen expands the inspector and its controls (Esc exits). WebGL is the default, with Canvas compatibility fallback. Grids are off by default. Show slice & highlight hides both the 2D slice and its 3D plane; cutaway remains independently available. Right click locks a single chunk, right drag selects up to 16×16. GPU geometry contains only exposed faces and is cached across orbit, zoom, grid and highlight changes; selection/cutaway changes may still require CPU meshing. No external libraries are required.

Validation: node --check map.js and volume_gl.js; node map_ui_test.js (real WASM, simulated DOM); node volume_gl_test.js (mock GL API, geometry counts and buffer reuse); node test.js; node map_stats_test.js. Physical browser WebGL and fullscreen rendering not verified: headless Chromium failed EGL initialization and timed out. No measured GPU FPS improvement claimed.

## V59n — HDDA ray slice inspector

In `simulator.html`, the ray inspector has a separate HDDA screen reference. Pick X (screen column) or Y (screen row) then click the screen to choose the slice. Hover a pixel on that slice or a ray segment to highlight the corresponding ray, even when the all-ray overlays are disabled. The plot projects the actual fixed-point ray directions and hierarchy exit/hit distances into the oblique ray plane. Colored polygons outline intersections with visited empty 1/2/4/8-voxel cubes; the dim unit grid is world-aligned (hidden when too dense). Exit dots represent actual hierarchy advances, not all internal voxel-boundary events. A miss terminates at the last recorded traversal distance. The inspector uses HDDA only, independent of the benchmark renderer, and does not trace Plane/Vertical Sweep internals yet. Crosshair is a display overlay. Ray data is cached per selected slice; hover and checkboxes only redraw it.

Map inspector slider restored to 0.25–1.8×; wheel keeps independent zoom up to 100×. The slider saturates at 1.8× until explicitly moved. The C++ trace hooks compile to no-ops on firmware; no device reflash is needed. WASM was rebuilt. Tests: `node ray_test.js`, `node ray_ui_test.js`, `node map_ui_test.js`, `node volume_gl_test.js`, `node test.js`. Canvas UI tests use a mocked DOM, not a real browser.

### V59o — live simulator playground

`simulator.html` has one game canvas, with the ray plot alongside it. Click in Play mode to request pointer lock; WASD, Space, Shift and mouse look use `engineStepPhysics`, and left/right click mine/place while locked. Escape releases input without resetting the world or toggling pause. Pause independently freezes physics; ray selection and display controls remain available. Click to select ray slice enters click/drag inspection mode; selecting Play then clicking the canvas resumes mouse look. A chosen screen pixel stays selected as the camera moves. Hide the ray plot to use the selected renderer without tracing; when visible, the live viewport uses HDDA so its trace is accurate. The benchmark buttons pause the playground and keep their separate renderer comparisons. Screen width changes the CSS display size (128–1200 px target, constrained by viewport); engine resolution remains 128×112. Live updates target up to about 30 fps, actual rate depends on host and trace drawing cost. Browser state is in memory until normal world storage operations occur; no new explicit save button. WASM adapter and JS host changed; ESP firmware is unchanged. `node playground_test.js` tests real WASM movement and matching traces, plus simulated DOM controls (not browser pointer lock itself).

## V59p — Browser limits and ray locking

Includes the redesigned simulator HTML and the independent grid/hierarchy controls. Browser-only limits: 1–255 ray steps, 16–3844 requested pool slots, and 4–31 horizontal chunks per side. Defaults retain the reference 44 steps, 40 slots and 5 columns. Actual allocation is capped by the active window; occupied slots exclude air. Applying a different pool/window saves dirty world data first and reloads around the same global camera position; generation is synchronous and large changes may stall briefly. Limits are session settings (not persisted as preferences); the existing world metadata may restore a previously saved window on reload. Browser arenas are now two 1.4 MB static buffers. Firmware limits and config layout are unchanged. The remaining caps are due to packed 8-bit lane coordinates and ray-step counters.

Click the ray plot to lock a screen ray; click again or use Unlock selected ray to release it. Hover cannot override the lock, but explicitly selecting a new slice/pixel or changing axis clears it. The locked pixel's trace continues updating with gameplay. The renderer selector now controls gameplay even with the HDDA reference plot visible; Vertical Sweep has a different projection.

Validation: default renderer and storage tests, 43,008-ray HDDA regression, mock DOM playground/lock tests, map UI tests and maximum-size pool allocation passed. At 255 steps and 31 columns in the default test scene, all Plane widths differ from HDDA at 18 of 14,336 pixels; this extended-range discrepancy is unresolved. Real browser interaction and timing not verified. Run `node limits_test.js` for the extended-range test.
