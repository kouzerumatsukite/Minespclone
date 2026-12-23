# V64dj — Bring DEVELOPMENT.md status up to main

**Timestamp:** 2026-12-23 09:39 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Docs only. The Hardware line now lists what the owner reported on a board (Arduino build last flashed at V63gs; `nosdk8266` boots since V64q; `nonos8266` SPI async confirmed after V64v) and what is host, emulator or cloud-compile only. Section 1 is marked as a 2026-12-10 snapshot, the validation board gains rows for V63gs, V63hx, V64a–V64i, V64ab and nosdk32/ESP32, "Next up" opens with the current priorities, and the three tests listed as failing are recorded as passing.

## Validation
- host tests: `tests/ui/run.sh` rc=0; `font_adapter_test`, `oled_menu_test`, `native_test` build and pass by hand.
- hardware: no new claims; hardware statements come from the owner's earlier reports in the project notes.
