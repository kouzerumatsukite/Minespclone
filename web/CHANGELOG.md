# Browser Simulator HTML Changelog

This file tracks the browser-facing simulator (`web/simulator.html`) independently from firmware and renderer changes. The uploaded standalone HTML from the earlier conversation is an older V61B-era snapshot; the current source of truth is the HTML included in this archive.

**V63gn:** the laboratory page is now `web/renderlab.html`. `web/simulator.html` is a new page: the device simulator, which runs the whole firmware UI built with Emscripten (`build-sim.sh`). The entries below are about the render lab.

## V63hr — 2026-12-16 20:50 WITA
- **Sky clouds** select (under Enable fog): Off, Fast (a flat cloud layer) or Fancy (blocky 3D clouds), in every renderer's textured view. Fast by default; not saved with the scene. The clouds drift slowly east while the game runs.

## V63hk — 2026-12-15 21:30 WITA
- New blocks **Glass** (14) and **Cactus** (15) in the block palette, the Chunk inspector and map.html; keys 4 and 5 pick them in the device simulator (after `sim.wasm` is rebuilt).

## V63hj — 2026-12-15 21:20 WITA
- Normal textured view in **natural colours**: the texture palette is less saturated (olive grass, brown dirt, grey stone, pale sand, deep blue water, tan planks).

## V63hi — 2026-12-15 21:04 WITA
- Viewport outputs **N×N×N shaded occupancy**, Flat block ID, Hierarchy RGB and the voxel wireframes use the Chunk inspector's block colours and face shades; so do the device's own TFT render styles.

## V63hh — 2026-12-15 19:47 WITA
- Chunk inspector: **Blocks** now draws in **Canvas 2D** too (it was blank), face by face like map.html, farthest voxels first; info line shows faces · culled · off screen · faces drawn · fills.

## V63hg — 2026-12-15 18:21 WITA
- Chunk inspector info line, live with Blocks on: **faces · rects merged · culled · rects drawn · draw calls**; `chunk_inspector.js` loads with a version query so the browser fetches the new one.

## V63hf — 2026-12-15 18:09 WITA
- Chunk inspector Blocks view: same-block faces merged into rectangles, back faces skipped, and a **Grid** button to show or hide the lines between blocks.

## V63he — 2026-12-15 17:49 WITA
- Chunk inspector: **Blocks** button draws the blocks inside loaded chunks, like map.html's volumetric view, and works with the cut. WebGL only. Data boxes keep only their outlines while it is on.

## V63hb — 2026-12-14 08:37 WITA
- Chunk inspector on touch screens: **pinch to zoom**, **two-finger drag to pan**; one finger orbits as before.

## V63ha — 2026-12-14 08:29 WITA
- Chunk inspector: **Fills** and **Outlines** toggle buttons, and a **cutaway** like the map page's: Cut (Off / Keep lower side / Keep upper side / Slice only), Axis (X / Y / Z) and an Index slider showing the chunk coordinate. Moving the slider while Cut is off turns on "Keep lower side". All saved with the view.

## V63gx — 2026-12-14 07:54 WITA
- Chunk inspector: **WebGL is the default** and now draws real 3D on the GPU (instanced cubes, projection and face culling in the shader); Canvas 2D is the fallback when WebGL is unavailable, fails or loses its context, and can still be chosen. The choice is remembered.
- The viewport, **Ray inspector** and **Chunk inspector** sit side by side and wrap only when there is no room; the chunk legend moves under the view when its panel is narrow.

## V63gw — 2026-12-13 01:10 WITA
- Chunk inspector has a **Canvas 2D / WebGL** renderer selector. WebGL batches projected face fills and outlines into GPU draws; Canvas 2D remains the fallback. Camera controls, hover details, legend and engine snapshot data are unchanged.

## V63gv — 2026-12-13 00:28 WITA
- The "Show ray slice plot" button is now **Ray inspector**; a **Chunk inspector** button beside it opens a full-width 3D view of the streaming window's subchunks around the player, coloured by residency (see `docs/version_history/V63gv_Chunk_Inspector.md`). Wheel zooms, left drag orbits and tilts, right drag / middle drag / Shift + drag pans, double click resets.

## Current archived UI — 2026-12-05

### Workspace and layout
- Organize the simulator as a three-column desktop workspace when the console is open: console, viewport, and Ray Inspector.
- Keep the console full-height and sticky on desktop, with its splitter and responsive fallback when the available width is insufficient.
- Add responsive wrapping behavior for the console, viewport, and inspector; collapse to a single-column flow on narrower screens and touch layouts.
- Keep the viewport sticky only while the Ray Inspector remains beside it, and release sticky positioning when the inspector wraps below.
- Add a UI-scale control (50–125%) alongside the independent viewport-size control, and persist the selected UI settings with the scene preferences.

### Console
- Add the local simulator command/log console with bounded history, command entry, timestamps, autoscroll, clear, and visibility controls.
- Keep local WASM command execution separate from the firmware remote-controller WebSocket console.
- Add the remote-device console path using the firmware `/ws` endpoint and its `C:/...` command protocol, with editable endpoint configuration and command-scoped log capture.

### Ray Inspector
- Retain the interactive ray-slice inspector with traversal statistics, event overlays, grid controls, hierarchy/step/hit visualization, and pan/zoom interactions.
- Refine the inspector toolbar into responsive grouped tiles with consistent control heights and whole-group wrapping.
- Keep the inspector usable alongside the viewport at desktop widths and below it when the workspace wraps.

### Touch and gameplay UI
- Reveal touch controls on touch input and switch the viewport card into its touch-specific ordering/layout.
- Keep the movement joystick separate from action controls; arrange Copy/Mine/Place and Jump/Sneak in compact action stacks.
- Preserve the same keyboard/gameplay controls while mapping touch actions to the corresponding movement/action inputs.

### Scene and preferences
- Embed a default scene snapshot so the simulator opens with a ready-to-render world.
- Persist scene state and UI preferences, including viewport size, UI scale, inspector options, and selected render/output modes.
- Keep the world-map laboratory as a separate linked tool.

## Earlier UI milestones represented in the current HTML

- **Initial V59-era simulator:** standalone WebAssembly virtual laboratory with the viewport, renderer controls, world/scene setup, status display, and ray-slice visualization.
- **V61B-era inspector/workspace refinement:** responsive Ray Inspector controls, improved viewport/inspector arrangement, and UI-scale support.
- **Console workspace iteration:** introduce the dedicated console column and full-height desktop layout, then refine wrapping and sticky behavior for the console, viewport, and inspector.
- **Current archive integration:** consolidate the current viewport, local and remote console UI, responsive inspector, touch controls, saved preferences, and embedded scene into the archived `web/simulator.html`.

## Notes

- This is a UI changelog, not a claim that every listed feature was first introduced on the same date or in one release.
- Engine/firmware behavior and WASM build changes remain documented in `docs/CHANGELOG.md` and the corresponding version-history notes.
- Browser visual interaction still requires manual validation in a real browser; syntax checks and automated tests do not replace that check.

## V63j — Two-thumb touch controls

The touch layout now places the movement joystick on the left and the five action buttons on the right; the block palette remains below.
