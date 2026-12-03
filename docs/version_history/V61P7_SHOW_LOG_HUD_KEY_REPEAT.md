# V61p.7 — Show Log HUD and held-key scrolling

## Show Log layout

- The two-line STA/AP HUD remains pinned to the absolute bottom of the TFT in both the normal menu and full-screen Show Log mode.
- The Show Log history viewport starts below the title and ends above the 16-pixel HUD. History scrolling calculates its visible-row count from this reserved viewport.
- This keeps the log viewer effectively full-screen without allowing log rows to overwrite network status.

## Navigation repeat

- Up/down key-down still causes one immediate navigation step.
- If the same direction remains held for 1,000 ms, navigation repeats every 120 ms.
- Releasing the key stops repeat. Holding both up and down cancels directional repeat until one direction remains.
- Serial keyboard navigation remains event-based and does not repeat, since it has no held-key state.

## Validation

- All eight native C++ test programs pass.
- `sh build-wasm.sh` completes successfully; the WASM engine is unrelated to this firmware-only input/display change.
- ESP8266 target compilation and physical TFT validation remain pending because the ESP8266 Arduino toolchain and hardware are unavailable in this environment.
