# V63dn — Literals to Flash
**Timestamp:** 2026-12-10 17:46 WITA (UTC+08:00)
The owner asked where the firmware's debug strings live. Formats given to `platformLog`, `platformSerialPrintf`, `platformSnprintf` and `MENU_FMT` are `PSTR()` (flash) and menu texts are `PROGMEM`; the formatted text is on the stack only during the call. But a plain literal that is not a format (a `%s` argument, a path, a `static const char x[]`) stays in RAM for the whole run on the ESP8266. Those were moved to flash:
- `platform_flash.h`: `platformAppendf(buf, cap, pos, "fmt", ...)`, append with a flash format, so optional words are formats of their own instead of `cond ? "word" : ""` arguments. (`%S` for flash-string arguments is not used: not documented for the ESP8266 core, and it means a wide string on host and ESP32.)
- PX1 log settings: `logPx1TableName(ti, buf, n)` builds "scan" / "N B" in the caller's buffer (was a RAM table); the session-start serial line and both PX1 menu hints are built with `platformAppendf`.
- Session log header: `PROGMEM`, copied to the stack with `platformFlashCopy` for the write.
- Benchmark PX1-K: file paths from `px1bench::path(id)` (stack buffer), stop/fail reasons are codes (`Why`) turned into text with flash formats, the column-header line and ok/MISMATCH are formats, `runTableName` writes to a buffer.
- Splash title, version and subtitle: `PROGMEM` + `platformFlashCopy`.
- The two raw `Serial.printf` calls (LittleFS format result, display detection) now use `platformSerialPrintf`; the display line is built with `platformAppendf` (its wiring names and suffixes were RAM literals).
- Estimated RAM saved: about 0.9 KB of `.rodata` (not measured: needs an ESP8266 build's map file). Not covered: the rest of the firmware's non-format literals (`device_files.h`, `server.h`, `world.h` and others have some); a full audit is a separate job.
- Validation: source + host tests (`tests/ui/run.sh` rc=0; the host build defines `ESP8266`, so the `PSTR`/`snprintf_P` macro path compiles and runs against the mock). Firmware compile and hardware not run.
