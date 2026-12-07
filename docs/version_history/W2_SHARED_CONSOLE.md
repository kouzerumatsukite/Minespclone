# W2 — Shared command console

## Architecture

- `worldCommandPaths[]` in `firmware/minespclone/world.h` is the command-path registry.
- `worldHandleConsoleCommand()` remains the single command executor for ESP8266 and WASM.
- `/help`, `/help set`, `/help set player`, and `/help set chunks` are handled by that executor.
- WASM exposes `labCommandBuffer`, `labCommandRun`, `labConsoleRead`, `labConsoleClear`, `labCommandPathCount`, and `labCommandPath`.
- The simulator console invokes the WASM executor directly. It does not use WebSocket.
- The ESP remote console sends `C:/...` commands over `/ws`; the firmware queues them and invokes the same executor in the engine loop.
- The ESP WebSocket `H:` request returns autocomplete candidates from `worldCommandPaths[]`.
- Device `platformLogImpl()` forwards log output to connected WebSocket clients regardless of console visibility. The browser keeps a bounded 400-entry display buffer.

## UI behavior

Both console interfaces have a left-side hideable panel, command textbox, timestamp toggle, autoscroll toggle, and clear action. Hiding a panel does not stop log reception. Local and remote logs are independent. Command history is bounded to 80 entries.

The simulator's `/` shortcut opens its local console and releases pointer lock so the textbox can receive keyboard input. The remote controller's `/` shortcut opens the ESP console.

## Validation

- `./build-wasm.sh` succeeds.
- `node --check web/lab.js` succeeds.
- Inline simulator and remote-controller scripts pass `node --check` extraction checks.
- `tests/javascript/console_command_test.js` passes.
- `tests/javascript/freefly_controls_test.js` passes.
- `tests/javascript/freefly_ceiling_test.js` passes.
- Browser visual interaction and ESP8266 hardware compilation/session remain to be verified on device.
