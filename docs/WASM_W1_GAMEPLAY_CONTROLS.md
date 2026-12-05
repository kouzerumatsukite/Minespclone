# WASM W1 — Gameplay Controls

## Scope

Synchronize the browser simulator's free-fly input behavior with the firmware gameplay loop while retaining the shared `engineStepPhysics()` movement and collision implementation.

## Changes

- Added the firmware-matching double-Space edge detector to `labStepAnalog()`.
- A second Space press within 350 ms toggles `player.freefly` and clears vertical velocity.
- The Space press that triggers the toggle does not also count as a jump/ascend input for that step.
- Shift remains the shared physics `sprint_req`: it sprints while walking and descends while free-flying.
- Free-fly and noclip remain independent flags; the free-fly toggle does not implicitly enable noclip.
- Added `labPlayerMode()` and `labSetPlayerMode()` WASM exports for upcoming browser status/command integration. Bit 0 = noclip; bit 1 = free-fly.
- Reset the double-Space detector when initializing or changing scenes.
- Updated the simulator's control hint to document double-Space and Shift behavior.

## Validation

- `./build-wasm.sh` — passed.
- `node tests/javascript/freefly_controls_test.js` — passed: double-Space enable/disable, Shift descent, independent noclip state, and scene reset.
- Browser visual/input interaction still requires a manual browser check.

## Controls

- WASD: movement
- Mouse: look
- Space: jump; tap twice within 350 ms to toggle free-fly
- Shift: sprint while walking; descend while free-flying
- In free-fly, Space ascends after the toggle press has been released
