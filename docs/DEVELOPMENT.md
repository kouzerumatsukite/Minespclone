# DEVELOPMENT: current status and roadmap

- **Last updated:** 2026-12-08 02:25 WITA (UTC+08:00)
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
| ⬜ Compile for ESP8266 and ESP32 | V | pending |
| ⬜ Flash and collect serial logs | V | pending |
| ✅ Changelog timestamps patched from the history archive | docs | done 2026-12-08 |
| ✅ `docs/MAP.md` and `tools/gen_code_map.py` | docs | done 2026-12-08 |
| ✅ Regenerate `MAP.md` after the merge | docs | done 2026-12-08 01:56 WITA |
| ✅ README, ROADMAP, AGENTS updated; `web/status.html` and `web/doc.html` (Markdown viewer) added | docs | done 2026-12-08 01:56 WITA |

## 2. Validation board

Levels: source written → host tests → native/WASM build → firmware compiles → runs on hardware → validated on hardware. A pass at one level says nothing about the next.

| Feature | Source | Host tests | Native/WASM | Firmware compile | Runs on hardware | Validated |
|---|---|---|---|---|---|---|
| V63n baseline (TFT wrap, OLED marquee) | ✅ | ❔ | ❔ | ❔ | ❔ | ❔ |
| V63o failure handling | ✅ | ✅ | ✅ native + WASM build | ⬜ | ⬜ | ⬜ |
| V63p retry lane and diagnostics | ✅ | ✅ (ASan/UBSan) | ✅ native + WASM build | ⬜ | ⬜ | ⬜ |
| V63q /files Stage 1 | ✅ | ✅ (mock + JS) | n/a (ESP-only) | ⬜ | ⬜ | ⬜ |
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
- ⬜ `ESP.getFreeContStack()` in `worldLoadProbe()` (world.h): uncompiled
- ⬜ Platform io-probe in `device_platform.h`: uncompiled; it measures net heap change, not peak transient allocation
- ⬜ Real LittleFS heap and stack behavior under load: unmeasured
- ⬜ Y ≥ 2047 fixed-point overflow
- ⬜ Renderer audit: not started
- ⬜ `tests/cpp/native_test.cpp` does not compile: `MinespcloneDiag` is not declared at `renderer.h:1595`. Same error on the V63n baseline, so it predates the merge; found 2026-12-08. The desktop smoke test and the streaming test build fine.
- ⬜ Default admin password is `change-this-admin` (`ADMIN_PASSWORD` in `server.h`): change it before exposing /files on a network

/files (V63q)
- ⬜ `File::isDirectory()` and `Dir::isDirectory()` against the installed ESP8266 core
- ⬜ `beginResponse(LittleFS, …)` against the installed ESPAsyncWebServer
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

1. ⬜ Compile V63p with and without `MINESPCLONE_STREAM_STATS` on ESP8266, then ESP32.
2. ⬜ Flash, read boot logs, report `[FPS]`/`[POOL]`/`[STREAM]` lines.
3. ⬜ Compile V63q and open `http://<ESP-IP>/files`.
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