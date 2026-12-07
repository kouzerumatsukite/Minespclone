# DEVELOPMENT: current status and roadmap

- **Last updated:** 2026-12-08 04:24 WITA (UTC+08:00)
- **Baseline:** V63n tree with V63o, V63p and V63q merged (archive `Minespclone-v63q.zip`). Merged files verified identical to the patch bundles.
- **Code index:** `docs/MAP.md` (regenerate with `python3 tools/gen_code_map.py`) · **Plans:** `docs/ROADMAP.md` · **Live page:** `web/status.html` (rendered by `web/doc.html`)

Edit this file often and delete stale lines. Finished work goes to `docs/CHANGELOG.md` with a timestamp. Use WITA times, and write "unknown" instead of guessing.

Legend: ✅ done · 🟡 partial · ⬜ pending · ❔ not recorded · 📝 planned or proposed · ⛔ blocked

---

## 1. Active work

| Item | Track | Status |
|---|---|---|
| ✅ V63o streaming failure handling (patch built 2026-12-07 21:10) | V | native tests pass |
| ✅ V63p streaming scale and diagnostics (patch built 2026-12-07 22:29) | V | native stress tests pass |
| ✅ V63q /files Stage 1 read-only browser (patch built 2026-12-07 23:34) | V tools | host and mock tests pass |
| ✅ Merge V63o/p/q onto the V63n tree | owner | done; files match the bundles |
| ✅ Re-run tests on the merged tree | V | streaming (0 failed), /files C++ (ESP8266 and ESP32 variants), /files page JS incl. map import, desktop smoke, WASM build: all pass |
| ✅ Compile V63q (with V63o/p) for ESP8266 | V | compiled and flashed by owner 2026-12-08; ESP32 compile still pending |
| 🟡 Flash and collect serial logs | V | boot and menus OK; creating a world fails on heap (section 4); streaming logs not yet seen |
| 🟡 V63v: remaining literals to flash (`platform_flash.h`): about 2.4 KB `.rodata` by host measurement | firmware | host-compiled and host-run; ESP8266 compile pending |
| 🟡 V63w: OLED menu reads the shared description table and scrolls it as a 2-row marquee; legacy OLED text removed | firmware | host-compiled and host-run (OLED preview); real SSD1306 build and hardware pending |
| 🟡 V63x: console history uses one byte per cell (bit 7 = red); 768 B less heap at first log | firmware | host tests pass (`menu_console_test` fixed); ESP8266 compile and run pending |
| 🟡 V63y: one web handler and a 12-slot route table; expect about 1.3 KB more heap at boot | firmware | host-tested; ESP8266 compile and boot log pending |
| ✅ Host UI harness `tests/ui/` (`sh tests/ui/run.sh`): real firmware headers against mocks; golden snapshot of every menu page and action | tests | passes; both mutation checks fail as expected |
| ✅ V63t: legacy OLED menu text no longer compiled into TFT builds (about 2776 B of RAM) | V | preprocessor check of 46 call sites, and `device_ui.h` now compiles in the host harness; ESP8266 compile pending |
| ✅ V63s: log format strings moved to flash on ESP8266 (about 8158 B of RAM) | V | host tests pass; ESP8266 compile and the real saving pending |
| ✅ V63r: `/files` and `/admin` route order fixed; ESP8266 `/files` heap gate 9000 to 5000 B | V tools | verified on hardware: browse, props, hex, download and ZIP export work |
| ✅ Changelog timestamps patched from the history archive | docs | done 2026-12-08 |
| ✅ `docs/MAP.md` and `tools/gen_code_map.py` | docs | done 2026-12-08 |
| ✅ Regenerate `MAP.md` after the merge | docs | done 2026-12-08 01:56 WITA |
| ✅ README, ROADMAP, AGENTS updated; `web/status.html` and `web/doc.html` (Markdown viewer) added | docs | done 2026-12-08 01:56 WITA |

## 2. Validation board

Levels: source written → host tests → native/WASM build → firmware compiles → runs on hardware → validated on hardware. A pass at one level says nothing about the next.

| Feature | Source | Host tests | Native/WASM | Firmware compile | Runs on hardware | Validated |
|---|---|---|---|---|---|---|
| V63n baseline (TFT wrap, OLED marquee) | ✅ | ❔ | ❔ | ❔ | ❔ | ❔ |
| V63o failure handling | ✅ | ✅ | ✅ native + WASM build | ✅ ESP8266 | 🟡 boots; no world loaded yet | ⬜ |
| V63p retry lane and diagnostics | ✅ | ✅ (ASan/UBSan) | ✅ native + WASM build | ✅ ESP8266 | 🟡 boots; retry lane and stats not seen | ⬜ |
| V63q /files Stage 1 | ✅ | ✅ (mock + JS; mock missed the route-order bug, fixed in V63r) | n/a (ESP-only) | ✅ ESP8266 | 🟡 page loads; list API returned HTML (fixed in V63r) | ⬜ |
| D0 native adapter | ✅ | ✅ | ✅ | n/a | n/a | ✅ verified |
| D1 SDL2 presentation | ✅ | ❔ | ✅ | n/a | n/a | 🟡 mostly verified |
| D2 desktop input | ✅ | ❔ | 🟡 | n/a | n/a | 🟡 WASD and look; mining, placement, Escape unverified |
| D3 desktop runtime | 🟡 | ❔ | 🟡 | n/a | n/a | ⬜ |
| W0 build recovery | ✅ | ✅ | ✅ | n/a | n/a | ✅ |
| W1 gameplay controls | ✅ | ✅ (JS) | ✅ | n/a | n/a | ⬜ manual browser check pending |

## 3. Blocked or waiting

- ⛔ V63p and V63q wait on an ESP8266 compile and serial logs.
- ⛔ V63q hardware tests wait on the ESP build.
- ⛔ Container side: no PlatformIO or ESP toolchain, so firmware compiles can only be checked on my machine.

## 4. Open issues

Firmware / streaming
- ⬜ ESP8266 cannot create a world: `[Pool] Allocation failed: need at least 16 slots, target 5, heap 10048 B` (serial capture 2026-12-08 02:32). Spawn preload needs 17-18 chunks plus 4 reserved slots (at least 21-22 slots), so at least 8192 + 21 × 344 = 15416 B free at creation. The "16 slots" in the message is only the allocator minimum. Session logs from the device (`/logs`, 52 files) show free heap at boot falling in steps: about 19.5-22.4 KB (sessions 2-13), 17.3-17.7 KB (14-31), 14.6 KB (33-45), 12.2-12.5 KB (46-51); worlds were last created in sessions 9-11. So it predates V63n.
- 🟡 Cause found in the V63r ELF (2026-12-08 03:00): static DRAM is 60600 B of 81920 B. `.rodata` 26768 B (sketch literals 19918 B, 929 strings, 811 untagged UI/reply strings, 140 printf formats 5814 B), `.bss` 31560 B (WiFi SDK about 25800 B, `wdev.o` alone 12168 B; sketch 5548 B), `.data` 2272 B. V63s moves the log formats to flash. V63t drops the legacy OLED menu lines (2776 B). Still in RAM after V63t: menu labels and values (about 417 B), the rest of `renderMenuScreenTft`'s literals, `U|error|...` and `/admin` replies, command help, `snprintf` formats (90 call sites), libstdc++ error strings. `sweep_slope`/`sweep_inv_slope` (448 B each) are rewritten every frame from the camera pitch, so they cannot move to flash.
- ✅ `ESP.getFreeContStack()` in `worldLoadProbe()` (world.h): compiles on ESP8266 (runtime not exercised: no world loaded)
- ⬜ Platform io-probe in `device_platform.h`: uncompiled; it measures net heap change, not peak transient allocation
- ⬜ Real LittleFS heap and stack behavior under load: unmeasured
- ⬜ Y ≥ 2047 fixed-point overflow
- ⬜ Renderer audit: not started
- ⬜ The menu is only partly database-driven: `menu_tft_descriptions.h` holds descriptions in flash, but labels, values, item order and input handling are still hard-coded in `menuBuildItems`, `menuTftItemIdForIndex` and `menuItemCountForState`.  `tests/ui/` now pins current behaviour with a golden snapshot, so the refactor can be checked on the host.
- ⬜ Three older host tests fail on the tree from before V63s too (found 2026-12-08): `font_adapter_test` (`platformYield` not declared at `device_font.h:52`), `menu_console_test` (fixed in V63x), `oled_menu_test` (`canvas.pixel(x,39)` assertion)
- ⬜ `tests/cpp/native_test.cpp` does not compile: `MinespcloneDiag` is not declared at `renderer.h:1595`. Same error on the V63n baseline, so it predates the merge; found 2026-12-08. The desktop smoke test and the streaming test build fine.
- ⬜ Default admin password is `change-this-admin` (`ADMIN_PASSWORD` in `server.h`): change it before exposing /files on a network

/files (V63q)
- ✅ `File::isDirectory()`, `Dir::isDirectory()` and `beginResponse(LittleFS, …)` compile on the owner's ESP8266 core (runtime pending the V63r re-flash)
- ⬜ Re-flash V63r, open `/files`, confirm the list loads
- ⬜ Memory use during large downloads and exports; concurrent connections
- ⬜ Large-world export in a real browser
- ✅ 600/608/609-entry display cap and export completeness (tested)
- ✅ Duplicate selection (parent folder plus child) deduped

Docs
- ⬜ Changelog timestamps unknown: V63c, V63h, V62v (no package in the archive)
- ⬜ V61c, V61B, V61 have times without a timezone
- ⬜ V60f–V60j dated 2026-11-30, but packages say 2026-12-01 08:14–08:15
- ⬜ V61p.3 recorded as 14:10:20, package says 22:11

## 5. Next up

1. ⬜ Compile V63t (includes V63s) for ESP8266, flash, send the new `.elf` and `.map` to measure the real `.rodata` saving.
2. ⬜ Create a world (needs 15416 B free at creation), then read `[FPS]`/`[POOL]`/`[STREAM]` lines. If still short: move menu text and replies to flash.
3. ⬜ Compile with `MINESPCLONE_STREAM_STATS` on ESP8266, then ESP32.
4. ⬜ Test a damaged region file on hardware (rename + mkdir trick).
5. ⬜ After any code change: rerun `tools/gen_code_map.py`, update this file and the changelog.

## 6. Decisions made

- ✅ /files is a new route behind `adminAuth`.
- ✅ /files is read-only while a world runs; writes only when no world is running (Stage 2+).
- ✅ Export as ZIP (client-side, store method) and simulator map-JSON; import later.
- ✅ A corrupt record is preserved until an intentional save.
- ✅ Regenerated chunks are not auto-marked dirty.
- ✅ V63p and V63q were built as independent patch bundles and merged by the owner.
- ✅ Changelog entries carry a WITA time; unknown times are written as "unknown".
- ✅ Heap-low eviction is not used to recover memory from a fixed-size pool (V63o).

---

## 7. Roadmap

Full detail is in [ROADMAP.md](ROADMAP.md).

### V series (firmware/engine)

| Version | Topic | Status |
|---|---|---|
| V59 | Terrain generation | ✅ done |
| V60 | Architecture refactor and decoupling | ✅ merged |
| V61 | Infrastructure, diagnostics, SSD1306 | ✅ baseline |
| V62 | Sparse chunk residency, heap and stack diagnostics | 🟡 check source before declaring complete |
| V63a–n | Residency, persistence, free-fly, console, TFT/OLED UI | ✅ V63n merged baseline |
| V63o | Streaming failure handling | ✅ merged, hardware pending |
| V63p | Streaming scale and diagnostics | ✅ merged, hardware pending |
| V63q | /files Stage 1 | ✅ merged, hardware pending |
| V64 | Visibility-aware chunk priorities, hierarchy, demand-driven loading | 📝 proposed |
| V65 | Performance lab and world editor | 📝 proposed |
| V66 | Authoritative ESP world server | 📝 proposed |
| V67 | World import/export and external sync | 📝 proposed |
| V68 | WebGL gameplay | 📝 proposed |
| V69 | Synchronized LCD mode | 📝 proposed |
| V70 | RGB565 compression | 📝 proposed |
| V71 | ESP-to-browser framebuffer streaming | 📝 proposed |
| V72 | Browser-to-ESP framebuffer streaming | 📝 proposed |

### /files workbench (V63q branch)

| Stage | Scope | Status |
|---|---|---|
| 1 | Read-only browse, properties, hex view, R55 and meta.bin inspector, download, ZIP and map-JSON export | ✅ built, hardware pending |
| 2 | Copy, move, rename, delete, mkdir (only while no world runs) | 📝 planned |
| 3 | Format with typed confirmation, ZIP/JSON import with validation, backup and restore | 📝 planned |
| 4 | Scene import into map.js, integrity scan, folder diff, slot clone, "damage test" action | 📝 ideas |

### Desktop (D series)

| Step | Topic | Status |
|---|---|---|
| D0 | Native engine adapter | ✅ verified |
| D1 | SDL2 presentation | 🟡 mostly verified |
| D2 | Input (mining, placement, Escape) | 🟡 partial |
| D3 | Runtime integration | 🟡 partial |
| D4 | Persistence integration | 📝 planned |
| D5 | Desktop UI | 📝 planned |

### Browser (W series)

| Step | Topic | Status |
|---|---|---|
| W0 | Build recovery | ✅ done |
| W1 | Gameplay controls | ✅ implemented, manual validation pending |
| W2–W5 | Not documented in the roadmap; do not invent milestones | 📝 undefined |

### Cross-cutting

- ✅ SSD1306 128×64 layout and defaults preserved (CS GPIO 4, DC GPIO 5, menu/preview flags 0).
- ✅ TFT word wrapping, OLED marquee (V63n).
- 📝 Target-specific display work continues as needed.