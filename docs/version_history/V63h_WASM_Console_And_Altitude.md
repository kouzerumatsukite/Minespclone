# V63h — Vertical Free-Fly, WebSocket Console, and Touch Layout

## Vertical flight
- Free-fly can rise above the configured terrain/world ceiling; the world remains finite and voxels outside its vertical bounds remain air.
- A generous Y ceiling of 30,000 protects the engine's 16.16 fixed-point camera coordinates from overflow.
- `/tp x,y,z` accepts Y values above the generated world height, up to 30,000. X/Z remain constrained to the active world window.

## Simulator WebSocket console
- Added a **Console log** button immediately before **Pause game**.
- The console connects to the firmware's existing `/ws` endpoint; its URL is editable for a remote device.
- Commands are sent using the existing `C:/...` WebSocket message protocol.
- Firmware replies with `C|queued` and streams command-generated `platformLog()` output as `O|...` messages.
- WebSocket log capture is enabled only while a queued remote command is executing, avoiding a broadcast flood from ordinary chunk/renderer diagnostics.

## Touch controls
- Kept the movement joystick as its own row.
- Left action stack fills its column in three equal rows: Copy, Mine, Place.
- Right action stack fills its column in two equal rows: Jump, Sneak.
- Sneak holds the same Shift input bit used by keyboard controls (sprint on foot, descend in free-fly).

## Validation
- `./build-wasm.sh` succeeds.
- `freefly_controls_test.js` passes.
- Added ceiling regression test: after upward free-fly movement, camera eye Y reaches 77.62 in a 32-block world.
- Simulator inline JavaScript passes `node --check`.
- Browser UI interaction and ESP8266 hardware compile still require on-device validation.
