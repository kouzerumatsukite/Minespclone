# DEVELOPMENT: current status and roadmap

- **Last updated:** 2026-12-17 18:11 WITA (UTC+08:00)
- **Version:** **V64h** (V64g + V64 tuning: with Load Order View, prefetch below ray demand skips subchunks evicted in the last 6 s (20-slot walk reloads 18 % → 0 %); a full turn at 20 slots stays a capacity limit; V64g: V64f + V64 R6 / R7 measured on the host, neither adopted: 0.5 % uniform subchunks, empty-group skip −0.2..−4.7 % model ray steps; firmware unchanged; V64f: V64e + V64 R5 ring-shift coordination: off the centre column the background save queue saves the edge the next shift drops first, `[RESIDENCY]` edge-presaves / shift-saves; V64e: V64d + V64 R4 eviction with Load Order View: never a subchunk ranked at or above the load, background loads only fill free slots, unseen before seen (seen = drawn in the last 8..16 frames or 1 s, or just loaded), clean before dirty, `[RESIDENCY]` evict unseen / seen / dirty; V64d: V64c + V64 R3 load order: protection bubble, then the subchunks the rays met first, then the view cone with surface subchunks first, then the rest, nearest first within each; Settings > Engine > Load Order View / Nearest; loads outside the bubble lose the physics eviction protection; `[RESIDENCY]` loads per class; V64c: V64b + V64 R2 column summaries: lowest terrain and highest possible block per window column, sky subchunks above it load as empty without the generator, edits still read from storage, `predicted-empty=` in `[RESIDENCY]`; V64b: V64a + V64 R1 unknown is not air: Settings > Render > Unknown chunks Air / Fog, Fog stops every renderer at unloaded subchunks in the sky colour, first-unknown bitmap per frame for R3, Chunk inspector bit 8; V64a: V63hz + V64 R0 residency metrics: `[RESIDENCY]` holes per frame, touched slots, shift and turn fill times with the `[POOL]` report and on Memory view > World pool, scripted walk / turn / dig host benchmark; behaviour unchanged; V63hz: V63hx + Pages firmware build fixes: `nonos8266/build-nonos.sh` executable, `nonos_boot.c` compiles against the esp8266 core 3.1.2 SDK headers, ESP32 storage stub gains `STORAGE_OP_RMDIR`; V63hx: V63hv + dual wiring OLED fix: after the TFT init, the OLED's I2C pins go back to GPIO, because the TFT's `SPI.begin()` had switched GPIO12 (the dual wiring's SCL) to HSPI MISO and the OLED stayed on its first frame; checked in `esp8266emu` (owner's fork) with both displays, not flashed; V63hu / V63hw are open PRs 28 and 14; V63hv: V63ht + grey OLED plane pages: Mux high, offset / start line nudges and Plane time per plane, e.g. plane 0 on 64 rows with the HUD and planes 1..3 on 48, /oled2.cfg v14; V63ht: V63hs + texel cache: textured pixels read their palette index from a RAM cache of 4-texel words (64 sets × 1..4 ways) instead of one flash byte per pixel; Render > Texture Cache Off / 320 / 640 (default) / 960 / 1280 B on the heap, 98.2 % hits at 640 B on host views; Crosshair moved to Display settings; pictures unchanged, not flashed; V63hs: V63hr + `nonos8266` target with blank-flash `phy_init_data` spoof, `nosdk8266` `.ctors` linker fix, `tools/esp8266emu-hspi-st7735.patch` virtual `128x128` ST7735 emulator, standalone `web/flasher.html` + `tools/builder_server.py` auto-download builder + GitHub Pages prebuilts, `web/home.html` landing page + unified 6-page nav + searchable `web/doc.html` Doc Navigator, `docs/ESP8266_TARGETS_AND_TOOLING.md`, and updated `AGENTS.md`; Linux build & HSPI emulator verified, not yet flashed; V63hr: V63hq + V63hn's clouds replaced by a lighter 32-bit version, Off / Fast / Fancy: a flat layer or blocky 3D clouds above the world in all four renderers, no division, 32-bit only, map and colours in flash, world-anchored, drift east 0.64 blocks/s with game time, rows stepped with adds, fade out by 112 blocks; Render > Clouds row saved at settings byte +23 (was +21); render lab "Sky clouds" select; firmware and `engine.wasm`, `sim.wasm` not rebuilt; V63hq: V63ho + `nosdk8266` links again: ROM trampoline for `__umulsidi3` added, picolibc's 64-bit multiply calls were out of `call0` range; ELF builds at 160 MHz with IRAM 3,388 B, DRAM 9,552 B, IROM 352,000 B; not flashed; V63hl–V63ho (PR 25): web CSS split, simulator IDBFS / sim-nosdk / touch UI / RAM profiles, V63hn clouds, bare-metal `nosdk8266` target, defaults LCD Only and Riverlands; V63hk: V63hj + glass (14) and cactus (15) blocks: textures, names, inspector / TFT style colours, keys 4 and 5; glass opaque to rays, no cactus in world generation; firmware and `engine.wasm`; V63hj: V63hi + natural texture colours: the 32-colour texture palette (`base_rgb`) retuned to less saturated tones, textures and shading unchanged, firmware and `engine.wasm`; V63hi: V63hh + render lab diagnostic outputs (shaded occupancy, flat block ID, hierarchy RGB, voxel wireframes) in the Chunk inspector's block colours and face shades; `engine.wasm` rebuilt; firmware TFT render styles (Block ID, Shaded, Grid, edge fallbacks) use the same colours; V63hh: V63hg + Chunk inspector Blocks drawn in Canvas 2D too, face by face, farthest voxels first on every axis; render lab only, firmware unchanged; V63hg: V63hf + Chunk inspector info line shows block faces · rects merged · culled · rects drawn · draw calls, live, `chunk_inspector.js` loaded with a version query; render lab only, firmware unchanged; V63hf: V63he + Chunk inspector Blocks view merges same-block faces into rectangles (greedy meshing), skips slices of faces turned away from the camera (back-face culling) and gets a Grid toggle; render lab only, firmware unchanged; V63he: V63hb + Chunk inspector Blocks view: voxels of loaded subchunks, exposed faces only, one GPU instance per face, new WASM export `labChunkVoxels`; firmware unchanged; V63hb: V63ha + Chunk inspector touch: pinch to zoom, two-finger drag to pan, one finger orbits; firmware unchanged; V63ha: V63gx + Chunk inspector Fills / Outlines toggle buttons and a map.html-style cutaway: Cut Off / Keep lower / Keep upper / Slice only, Axis X / Y / Z, Index slider; firmware unchanged; V63gy / V63gz are open PRs 13 and 14; V63gx: V63gw + Chunk inspector WebGL finished and the default: instanced cubes projected and face-culled on the GPU, Canvas 2D fallback when WebGL is unavailable, fails or loses its context; viewport, Ray inspector and Chunk inspector side by side, wrapping only when needed; firmware unchanged; V63gw: V63gv + Chunk inspector Canvas 2D / WebGL renderer selector; WebGL batches projected faces and outlines into GPU draws; Canvas fallback; engine snapshot API and firmware unchanged; V63gv + render lab Chunk inspector: 3D view of the streaming window coloured by subchunk residency, new WASM exports `labChunkInspect` / `labChunkInspectCells`, ray plot button renamed Ray inspector; firmware unchanged; V63gu: V63gt + docs only: V64 renamed Spatially Aware Chunk Residency, R3 gains the owner's ray-driven demand (each ray requests only the first unloaded subchunk it meets), validation principle added; V63gt: V63gs + docs only: ROADMAP.md status parts brought up to date and the V64 chunk residency plan written as milestones R0–R7; V63gs: V63gr + grey OLED Mux high row 16..64: planes on fewer rows, offset / start line moved to skip the parked rows, /oled2.cfg v11; V63gr: V63gq + Others > Experimental > Demo mode (Auto / Always / Off), desktop / browser simulator input ends the demo; V63gq: V63gp + why the 4x2 Bayer is transposed under V-Sweep, written down; V63gp: V63go + tuning demo Checker; V63go: V63gn + OLED Shade on the 4x2 Bayer with one level per face; V63gn: V63gm + device UI on desktop SDL2 / browser simulator, render lab renamed; V63gm: V63gl + USB keyboard / mouse host (Experimental, off by default) and font code out of IRAM; V63gl: V63gk + OLED Memory view body in line with the title; V63gk: V63gj + Memory view page names as titles; V63gj: V63gi + `sram_report.py --csv` lists every DRAM item; V63gi: V63gh + changelog trimmed to summaries with Details links; V63gh: V63gg + OLED Memory view menu 4 rows, out of the yellow band; V63gg: V63gf + Memory view print page / all to the log, scrolling menu, OLED highlight +1 px; V63gf: V63ge + Log storage > Convert logs: compress / recompress / uncompress with stacked progress bars, also from Memory view > Log; V63ge: V63gd + PX1 window Off: plain .txt logs, no compressor heap; V63gd: V63gc + Memory view: 6 pages (Heap, World pool, Log, Display, Render, Firmware), scroll, per-page Select menu; V63gc: V63gb + Memory view layout: TFT names on the OLED, right-aligned values; V63gb: V63ga + Memory diagnostics Exception 3 fix: flash strings copied to RAM before drawing, lint added; V63ga: V63fz + Others > Memory diag: live free heap / largest block / lowest free bars vs peak; V63fz: V63fy + SPI stream buffer 1,778 B: setup built on the stack, slots sized to their 80 MHz worst case; V63fy: V63fx + HUD pages written only when they change, 6 game pages per plane otherwise; V63fx: V63fw + grey planes 1..3 hold only the 768 B game area, HUD shared from plane 0; V63fw: V63fv + write order page by page only, native removed, SPI stream buffer −644 B; V63fv: V63fu + Show plane on I2C sends hidden pages black through a 128 B stack page, no 1 KB scratch; V63fu: V63ft + world pool holds back the grey OLED gameplay buffers before sizing; V63ft: V63fs + TFT footer URL line shows only while the name resolves (DNS on AP, mDNS on STA), else DNS inactive; V63fs: V63fr + TFT footer URL line in yellow; V63fr: V63fq + TFT menu footer rotates STA/AP and URL/clients+heap every 4 s; V63fq: V63fp + grey lab HUD shows free heap; V63fp: V63fo + OLED menu HUD: 4-slide slideshow STA / AP / URL / clients + heap; V63fo: V63fn + ESP32 roadmap E0–E8 in the docs; V63fn: ESP32 terrain generation on core 0 via generation jobs, committed by the streaming tick; ESP8266 unchanged; V63fm: ESP32 (Lolin32) SPI grey transports: VSPI dual output by DMA, async task; ESP32 not compiled yet; V63fl: I2C speed row 100 kHz..2 MHz with panel re-init, settings v10; V63fk: owner's grey setup as the default: 2 bit, 10 ms planes, osc 15, Park 16 with the HUD parked (offset 16, start 48), bottom pages, release page 4, precharge 2/3, VCOMH 00, beam up, Plane bars; V63fj: grey gameplay uses each output mode's dither between levels, 8x8 Bayer removed (EEPROM 0x5E), Nx7 Apply choices, ▲▼ HUD hint; V63fi: Show plane saved as a full byte, low bits per depth, used in gameplay, settings v9; V63fh measured −1,712 B DRAM; V63fh: SRAM hunt round 1: `tools/sram_report.py`, ~1.6 KB of DRAM texts/switch tables to flash; V63fg: SPI Clock default 10 MHz; owner: SPI grey mode works on hardware, panel receives up to 11.43 MHz; V63ff: SPI Clock: all 29 exact 80 MHz / n clocks, 400 kHz..80 MHz, panel re-init at each change, settings v8; V63fe: V63fd SPI transport confirmed on hardware by capture: 961/961 transactions intact at 400 kHz; decoder snapshot fix; V63fd: SPI STOP sent after SCL low so the panel releases its ACK (V63fb capture: no STOP reached the panel); V63fc: `tools/analyzer_decode.py`: logic-analyzer CSV/.zip/.7z -> I2C decode, SPI gap report, rebuilt plane pictures; V63fb: SPI transports: 7-byte blocks, chunks cut only at ACK or idle boundaries (each FIFO gap = both lines low, then SCL floats high: owner's second capture); V63fa: SCL-high chunk ends (insufficient); V63ez: lab serial trace; V63ey: Exception (9) fix, textCopy; V63ex: Disp offset / Start line, Mux low 1..64; V63ew: three write orders; V63ev: Show plane follows the bit depth, stream-safety fixes; V63eu: Release at in Park, Left/Right = row, Up/Down = value; V63et: Write order, Park+write release page, /oled2.cfg version 6; V63es: Park+write (hardware-confirmed by the owner); V63er: Show plane mask; V63eq: delayed C8h start line; V63ep: start line 64 - N for the parked rows; V63eo: version in the titles; V63en: Beam row, top-down scan with mirrored planes; V63em: NOP padding, ACK check + bus recovery, datasheet START/STOP timing; V63el: clean SSD1306 state on every init and grey session; V63ek: Mux sync "Park", Mux hold up to 20 ms; V63ej: plane brightness 1 per press, Left/Right auto-repeat; V63ei: Plane time up to 500 ms; V63eh: SPI speed list 400 kHz..16 MHz, 400 kHz default; V63eg: measured dual-SPI line order; V63ef: prebuilt FIFO chunks go back to back; V63ee: SPI Probe; must match `MINESPCLONE_VERSION` in `firmware/minespclone/firmware_version.h`, checked by `tests/ui/run.sh`).
- **Hardware:** the owner last flashed **V63dp** (ESP8266, 160 MHz, 2026-12-10 21:40): compiles and runs; Experimental > Benchmark PX1-K completed with every read-back ok, scan-w stable (numbers in the V63dq changelog). Before that **V63co** (ESP8266 + ST7735, TFT only, 2026-12-10 02:20): compiles (first DNSServer/mDNS build), Wi-Fi Mode page, Portal + DNS, `minespclone.local` over STA, AP login at 192.168.4.1 validated. Same flash showed the Log to Flash + Auto pool world-entry failure fixed (host only) in V63cp. The OLED-only board boot-looped on V63cc (fixed in V63cd, not yet re-run). V63dp ran on the ESP8266 (Benchmark PX1-K, 2026-12-10 21:40, below); V63dt–V63dv compiled for the ESP8266 by the owner (static RAM 52,548 → 46,868 → 46,088 → 44,256 B); V63dv also ran (2026-12-11 06:12: gameplay, Log to Flash, viewers, Benchmark PX1-K). V63dq–V63ds and V63dw–V63hx are host-validated only; the `nosdk8266` target (V63ho, V63hq, V63hr) is firmware-compiled and linked in a cloud build only, never flashed (V63ff's SPI transport and clock list confirmed by the owner up to 11.43 MHz) (except V63fd's SPI transport, confirmed by the owner's capture at 400 kHz) (V63es Park+write: confirmed on the owner's panel).
- **Code index:** `docs/MAP.md` (regenerate with `python3 tools/gen_code_map.py`) · **Plans:** `docs/ROADMAP.md` · **Live page:** `web/status.html` (rendered by `web/doc.html`)

Edit this file often and delete stale lines. Finished work goes to `docs/CHANGELOG.md` with a timestamp. Use WITA times, and write "unknown" instead of guessing. A changelog entry is a summary only (heading, timestamp, one or two lines, `Details:` link); the full text goes in `docs/version_history/`.

Legend: ✅ done · 🟡 partial · ⬜ pending · ❔ not recorded · 📝 planned or proposed · ⛔ blocked

---

## 1. Where things stand (2026-12-10)

- **OLED gameplay speed:** about 2 fps → median about 15 fps (17–20 standing still, ~30 looking at the sky) on the ESP8266 + SSD1306, from V63ax–V63bc hardware captures. Main steps: HUD drawn straight into the page buffer (87 → <1 ms), interlace back on OLED (trace ~50 → ~25 ms), chunk logs off by default categories, Stream Budget (no more 100–189 ms stream ticks).
- **The "1 fps lock" (V63bc capture):** LittleFS was full of session logs (2,072,576 / 2,072,576 B), so region appends failed and the ring shift retried a ~420 ms save every frame. V63bd added a save back-off and failure details; the owner wiped `/logs` (139,264 B used afterwards).
- **So that it cannot happen again (V63be–V63bk):** a Log Limit (default 256 KB, steps up to the flash size), a 128 KB flash reserve logs cannot touch, a FLASH FULL mode in gameplay (saves paused, edits kept in RAM, HUD warning), quit-time compaction that works with little free flash, and PX1-compressed session logs (~20% of the text size).
- **/files:** Stage 1 verified on hardware (V63r). Stage 2 (file operations, PX1-compressed transfers, live log view) written and host-tested in V63bm.
- **Display (V63bs–V63bt, V63cq):** one firmware for every wiring. The SSD1306 is looked for at boot on D7/D6 (OLED only, 2-bit capable), D4/D6 (dual with TFT) and D2/D1 (I2C default, OLED only; the owner's OLED board); nothing found = TFT only. The pre-V63bs D6/D4 wiring was dropped in V63cq.
- **First compile + boot since V63bd (V63cc–V63ce, TFT):** two crash fixes from captures (`pgm_read_word` → two byte reads; Debug Trace render loop), the Wi-Fi keyboard validated end to end.
- **Wi-Fi (V63cg–V63cj):** Wi-Fi Mode on its own page, captive portal + DNS + `minespclone.local`, network names and web login as `#define`s in `net_names.h`.
- **Checked on hardware (V63dp, 2026-12-10):** OLED board found on D2/D1 (`SSD1306 on the I2C default pins (SDA 4, SCL 5, 0x3C)`), Experimental > Factory reset (LittleFS formatted to 16 KB used, defaults written, `Software/System restart`), Benchmark PX1-K (format version 3 encode/decode, scan-w).
- **Waiting on:** a flash of V63ds (New World with Log to Flash on and a manual pool; Others > Restart, About, the other two Experimental resets; Auto picking Scan; PX1 v3 logs in the viewer and /files; spawn pool regrow with Log to Flash on) and the phone captive-portal popup check.

## 2. Active work

| Item | Track | Status |
|---|---|---|
| 🟡 V64h (V64 tuning): the streaming scan skips a view-cone / rest candidate that the pool evicted within `RES_PREFETCH_COOLDOWN_MS` (6000 ms), read from the existing 8-entry recent-eviction ring (now on `worldNowMs()`); bubble and ray demand never wait. Host benchmark, View order: 20 slots walk reloads 18 % → 0 %, holes/frame 126 → 120, back 20 % → 10 %; 28 slots unchanged or better. A 20-slot full turn still never fills (view needs ~30 data subchunks, 16 available). 0 B DRAM / IRAM | world.h, tests, docs | host-validated |
| ✅ V64g (V64 R6, R7): measurements only, `tests/cpp/residency_experiments.cpp` (not part of `run.sh`, 2.5 s). R6: 44 % of generated subchunks empty, **0.5 % uniform** (stone, Mountains / Riverlands / Mixed only), 55 % mixed; 0.2 uniform of 55 data subchunks in a 5×5 spawn window: shared slabs would save almost nothing, not adopted. R7: 12..81 of 108 2×2-column groups empty; in a model ray march (128 × 96 rays, 8 headings) a 16-block group skip cuts empty-space steps 6..35 % but all steps only 0.2..4.7 %: not adopted on host numbers; a board check with `TRAVERSAL_PROFILE` stays possible (ROADMAP may move it to V65) | tests, docs | host measurement |
| 🟡 V64f (V64 R5): `serviceDirtySaveQueue()` (`storage.h`) asks `saveQueueEdgeColumn()` first: when the player is off the centre column, the window edge the next ring shift drops (the axis whose shift line is nearer first) is saved before the round-robin, same 1.5 s pacing and deferred verify. FLASH FULL and the save back-off still refuse inside `saveOneDirtySubChunk()`, so a shift that cannot save is still refused (V63be). `shiftWorldRing()` counts the subchunks it still had to save. Second `[RESIDENCY]` line: `edge-presaves= shift-saves=`. The incoming edge's summaries (R2) were already computed one per tick after the shift. Cost (probe): +2 B DRAM, 0 IRAM | firmware | host test (`streaming_failure_test` `edgePresave`: prepared shift saves 0 of 2 edits, unprepared 2), `tests/ui/run.sh`; firmware compile and board run pending |
| 🟡 V64e (V64 R4): with Load Order View the streaming tick evicts through `evictForLoad()` (`world.h`): never the bubble, the protection envelope or a physics-recent slot, never a subchunk ranked at or above the load (seen lately counts as demand), background (rest) loads never evict; among the rest, idle (unseen and class rest) first, then clean before dirty, then the class furthest down the load order, then farthest. "Seen" is two 18 B halves of the touched-slot bitmap that turn over every 8 frames or 1 s; a fresh load counts as seen. Nearest keeps `evictFarthestSubChunk()`. Third `[RESIDENCY]` line gains `evict unseen= seen= dirty=`. Host benchmark at 28 slots: the turned view fills in 0.8 s (never before), turn holes per frame 801 → 126, the new edge fills on the walk (0/4 → 4/4). Cost (probe): +48 B DRAM, +5 B IRAM | firmware | host tests (`tests/ui/run.sh`, `evictOrder()`, benchmark, `streaming_failure_test`, `spawn_pool_retry_test`); firmware compile and board run pending |
| 🟡 V64d (V64 R3): streaming load order in `world.h` (`streamOrderPrepare` / `streamOrderClass`): one pass, smallest (class, distance) wins: protection bubble (body + subchunk below + 0.5 s movement lead), ray demand (first unloaded subchunk per ray from the R1 bitmap), view cone (yaw ± half FOV + 0.35 rad, integer dot product; 3×3 around the player; R2 surface subchunks first), rest. Settings > Engine > Load Order View (default) / Nearest (V63 order), EEPROM +22. Loads outside the bubble in the physics tick are `physics-ahead` and not physics-protected; that protection now uses `worldNowMs()`. Third `[RESIDENCY]` line and Memory view Loads b/d/v/r. Host benchmark: fewer holes per frame in every phase (28 slots walk 165 → 105, back 359 → 126; 20 slots walk 463 → 223). Cost (probe): +10 B DRAM, −5 B IRAM | firmware | host tests (`tests/ui/run.sh`, `loadOrder()`, both orders benchmarked, `streaming_failure_test`, `spawn_pool_retry_test`); firmware compile and board run pending |
| 🟡 V64c (V64 R2): column summaries in `residency.h` (2 B per window column: lowest terrain, highest block the generator can place incl. water and trees within 4 blocks), all at spawn preload then one per streaming tick, ring shift drops only the new edge; sky subchunks above `top` with no stored record load `RESIDENT_EMPTY` without the generator. `residency_predict_test.cpp`: every preset and generator version, 0 wrong of 1.09 M subchunks, 75 % of empty ones predicted. Cost (probe): +78 B DRAM, 0 IRAM | firmware | host tests (`tests/ui/run.sh`, `streaming_failure_test`); `[STALL]` stream-tick times on the board pending |
| 🟡 V64b (V64 R1): Settings > Engine > Unknown chunks Air / Fog (EEPROM +21, Air default, draws as V64a). Fog: HDDA, V-Sweep, Plane SoA / AoS stop at the first unloaded subchunk and draw the sky colour; crosshair and physics unchanged. 18 B first-unknown bitmap (first unloaded subchunk per ray, not the ones behind it), `first-unknown=` on `[RESIDENCY]`, Memory view First unknown, Chunk inspector bit 8. Cost (probe): +18 B DRAM, +76 B IRAM | firmware | host tests (`tests/ui/run.sh`, `unknownFog()` for all four renderers, OLED gameplay pictures unchanged in Air); firmware compile, fps and Fog look on the board pending |
| 🟡 V64a (V64 R0): residency metrics in `residency.h`: holes per frame (rays / V-Sweep columns that crossed an unloaded subchunk), touched pool slots (18 B bitmap), shift fill and 180° turn fill times; `[RESIDENCY]` lines (tag `residency`) with `[POOL]`, Memory view > World pool rows; `tests/cpp/residency_path_test.cpp` benchmark (pools 104 / 28 / 20). Cost (xtensa probe build): +90 B DRAM, +636 B IRAM in the six HDDA ray instances; `MINESPCLONE_RESIDENCY_METRICS 0` removes it | firmware | host tests (`tests/ui/run.sh`); firmware compile and hardware baseline pending |
| 🟡 V63hr: sky clouds Off / Fast / Fancy (replaces V63hn's) in HDDA, V-Sweep and both plane sweeps (texture output): Fast a flat layer 6 blocks above the world top, Fancy blocky 3D clouds 4 blocks thick (cell walk, shaded underside and sides); per-row Y reciprocal reused (32-bit only), 32x32 bit map and faded colours in flash, world-anchored, drift 0.64 blocks/s east with game time, sky rows stepped with adds, fade 48–112 blocks; Render > Clouds row (default Fast) saved at settings byte +23; render lab select. ESP8266 (`nosdk8266`) build vs V63hq: +552 B IRAM (Fast pixel code only), −1,576 B IROM, −552 B `.bss`, 224 B stack in V-Sweep, no 64-bit multiplies in cloud code; Fast ~1–2 ms, Fancy ~3–5 ms per full frame at half sky (not measured on the board). Not done: view from above, `sim.wasm` rebuild. Block id 11 (Cloud) is still unused. | Rendering | Host-tested; needs a flash to measure |
| 🟡 V63ht: texel cache: `texelRead()` (64 sets × 1..4 ways × 4 texels + tags, like the plane sweep cache) replaces the per-pixel flash atlas read in HDDA and `sweepShade`; other ways and the flash refill in `texelCacheSlow()`, out of line in flash; Render > Texture Cache Off / 320 / 640 / 960 / 1280 B (heap, settings byte +24); Crosshair moved to Display | firmware (renderer.h, menus) | host `texel_cache_test` (exact bytes and Off-equal frames for every size; 91.5 / 98.2 / 99.5 / 99.9 % hits on 72 views), frame hashes equal to V63hs, menu snapshots updated, `tests/ui/run.sh`; ESP8266 Arduino core 3.1.2 compile (IRAM −4 B, BSS +16 B, IROM +1,244 B) and `nosdk8266` compile; hardware pending: compare the OLED render profile shade time |
| ✅ V63hk: glass (14) and cactus (15) blocks: `BLOCK_COUNT` 16, atlas textures (glass 22/25/26, cactus on palette 27–29), names, flat colours in Chunk inspector / map.html / lab diagnostics / TFT styles (`style_block_rgb[16]`), keys 4 / 5 on serial, web controller, USB, SDL2, simulator. Not done: glass see-through (tracers stop at the first voxel), cactus world generation (needs generator 8), `sim.wasm` rebuild | firmware, engine.wasm, web | JS suite same as V63hj (26 pass); `tests/ui/run.sh`; textures checked via `labTexture` and a lab render |
| ✅ V63hj: natural texture colours: `base_rgb` entries 0–23 and 26 retuned (olive grass, brown dirt / bark, grey stone, pale sand, deep blue water, tan planks); atlases and shade factors unchanged | firmware (renderer.h), engine.wasm | `tests/ui/run.sh`; before / after frames and block textures compared |
| ✅ V63hi: lab diagnostic outputs (N×N×N shaded occupancy, flat block ID, hierarchy RGB, voxel wireframes) use the Chunk inspector's palette and face shades (top 1, X .78, Z .9, bottom .55); palette 16 entries; firmware TFT render styles use the same colours (`style_block_rgb`, `style_block_mul`) | engine (lab), web, firmware (render_output.h) | `diagnostic_palette_test.js` (new); `shade_mode_test.cpp` checks the firmware colours; normal frames unchanged vs previous `engine.wasm`; `tests/ui/run.sh` |
| ✅ V63hh: Chunk inspector Blocks in Canvas 2D: single faces painted voxel by voxel, farthest first on each axis, near-plane clipping, same-colour runs share a fill without Grid; `chunk_inspector.js?v=V63hh` | web | `chunk_inspector_test.js` (2D picture matches a ray cast pixel for pixel; facing faces equal WebGL's); `tests/ui/run.sh` |
| ✅ V63hg: Chunk inspector info line "blocks: N faces · M rects merged · C culled · K rects drawn · D draw calls", live per frame; `chunk_inspector.js?v=V63hg` in `renderlab.html` | web | `chunk_inspector_test.js` (details line shows the counters; draw calls equal one frame's draws); `tests/ui/run.sh` |
| ✅ V63hf: Chunk inspector Blocks view: greedy meshing (same-block faces merged into rectangles), back-face culling by slice range, Grid toggle (per-block lines kept on merged faces) | web | `chunk_inspector_test.js` (merged rectangles cover every exposed face once, one colour each; slice range matches a per-face facing test; drawn count < merged count; Grid on by default, saved); `tests/ui/run.sh`; 31×4×31 window: 174,898 faces → 22,691 merged, 13,343 drawn from the test camera; build about 100–170 ms in Node |
| ✅ V63he: Chunk inspector Blocks button: voxels of loaded subchunks in map.html colours, faces next to air / unloaded / the cut only, one instance per face (no greedy meshing), rebuilt only when blocks or the cut change; WebGL only; `labChunkVoxels` export | web, engine (lab export) | `chunk_inspector_test.js` (face count matches a reference count, instanced quads, Slice only at Y 0, mesh reused when unchanged, saved, disabled on an old engine.wasm); `tests/ui/run.sh`; 31×4×31 window: 174,898 faces, 75 ms to read and build in Node |
| ✅ V63hb: Chunk inspector pinch to zoom and two-finger pan on touch screens; one finger orbits; lifting a finger after a pinch keeps orbiting without a jump | web | `chunk_inspector_test.js` (pinch halves the distance at twice the spread, two-finger drag pans, zoom saved); `tests/ui/run.sh`; owner asked for it after trying V63gx on a phone |
| ✅ V63ha: Chunk inspector Fills / Outlines toggle buttons and cutaway (Cut, Axis, Index slider with the chunk coordinate) in both renderers; cells outside the cut are not drawn or picked; settings saved with the view | web | `chunk_inspector_test.js` (toggles, slice only, keep lower / upper, saved cut); `tests/ui/run.sh`; owner tried V63gx WebGL on a phone (screenshot) |
| ✅ V63gx: Chunk inspector WebGL finished and the default: one shared cube drawn instanced per state, projection matching the 2D camera and back-face dropping in the vertex shader, no per-frame CPU face projection; Canvas 2D used when chosen, when WebGL is unavailable or throws, or on context loss (back to WebGL on restore); renderer choice saved. Render lab: viewport, Ray inspector and Chunk inspector share one wrapping row; sticky viewport only while every shown inspector is in its row | web | `chunk_inspector_test.js` (mock WebGL 2: default, matrix vs 2D projection, fallback, context loss); `tests/ui/run.sh`; not tried in a real browser |
| ✅ V63gw: Chunk inspector renderer selector: Canvas 2D fallback or WebGL batched triangle / line draws for projected residency faces, state colours and dirty / victim outlines; player, hover and controls remain on the 2D overlay; snapshot API and firmware unchanged | web | `node tests/javascript/chunk_inspector_test.js` (including mocked WebGL upload/draw); full `tests/ui/run.sh` timed out in this environment; real-browser performance and visual check pending |
| ✅ V63gv: render lab Chunk inspector (`web/chunk_inspector.js`): subchunk boxes around the player in 3D by residency state (unloaded / loading / known air / has blocks / load failed, dirty and save-victim outlines), wheel zoom, drag orbit and tilt, right or Shift drag pan, hover details, legend toggles; exports `labChunkInspect` / `labChunkInspectCells` (bits 8..15 reserved for V64 flags); "Show ray slice plot" renamed Ray inspector | web | WASM build; `chunk_inspector_test.js`; `tests/ui/run.sh`; not tried in a real browser |
| ✅ V63gu: docs only. ROADMAP §8 V64 revised with the owner's plan: Spatially Aware Chunk Residency, R3 load order = protection bubble, explicit + ray-driven demand (first unloaded subchunk per ray only), view cone, the rest; R1 and R3 kept separate; RAM per milestone measured on the ESP8266 | docs | `tests/ui/run.sh`; no code changed |
| ✅ V63gt: docs only. ROADMAP.md status parts checked against the source and this file (V62, V63, V63o–q, ESP32, D/W simulators, SSD1306 and input, /files, the status table, display experiments); V64 plan written as milestones R0–R7 (ROADMAP §8) | docs | `tests/ui/run.sh`; no code changed |
| 🟡 V63hv: grey OLED Mux high per plane on plane pages (Plane k rows opens Pk Mux high, Pk Offset and Pk Start nudges, Pk Time (own Plane time or same), Back; shown for the planes in use): each plane sends its own A8 / D3 / start line when they differ, also with Mux sync Off; Mux low 1..64 again (no longer capped at Mux high); waits use the tallest plane's frame; Divider row shows the range; /oled2.cfg v14 (48 B; v13 loads with every plane on same time, v12 with no nudges, a v11 file gives every plane its Mux high) | firmware | host tests (`oled2_stream_test`, `oled2_menu_test`); firmware compile and hardware pending (try Mux high 0 = 64, 1..3 = 48) |
| ✅ V63gs (owner: 48 rows look good on the panel, 2026-12-14): grey OLED tuning row Mux high (16..64, default 64): planes A8 (N-1), offset D + N and (Beam Up) start S + 64 - N so they skip the parked rows; the park carries its own mapping (Beam Up; Beam Down still a frame later); refresh estimate per N rows; /oled2.cfg v11 (30 B); SPI stream buffer 1,925 B | firmware | host tests; owner flashed it and ran Mux high 48 with Mux low 16: looks good (2026-12-14) |
| 🟡 V63gr: Others > Experimental > Demo mode (Auto / Always / Off, EEPROM +20); desktop / browser simulator keys and mouse end the demo camera | firmware + desktop | host tests (`device_host_test`, goldens), native SDL2 build runs; WASM rebuild, firmware compile and hardware pending |
| 🟡 V63de: TFT live log, saved logs and About hide the STA/AP footer (13 rows instead of 11; status-only changes no longer redraw them); OLED log window text in Nx7 like the TFT | firmware | host tests (OLED golden: only the 3 log-viewer hashes changed); compile and hardware pending |
| 🟡 V63dd: About opens with the splash logo (TFT grass block 32 px, OLED cube drawn 2x) over "MINESPCLONE" centred in the Nx8 font; new marker rows `@L0..3` and `@T<text>`; TFT splash block moved into `tftGrassBlock()` (splash pixel-identical) | firmware | host `others_menu_test` + TFT/OLED host captures; compile and hardware pending |
| 🟡 V63dc: About screen polish: cube as the top logo, "Up/Down: line, L/R: page" hint, build time row, Thanks list as `*` entries, ChatGPT's own six-line note (between Gemini and Claude) | firmware | host `others_menu_test`; compile and hardware pending; note filled; firmware compile and hardware validation pending |
| 🟡 V63db: WASM CI build fixed — `platform_flash.h` skips `<stdio.h>`/`<string.h>` under `ENGINE_FREESTANDING` (broken since V63v / `b6934b7`) | WASM + firmware header | `sh build-wasm.sh` passes; wasm loads and renders in Node; desktop build + `tests/ui` unchanged; ESP compile and hardware pending |
| 🟡 V63da: About — Gemini's own portrait (under its entry) and note (above Claude's), as Gemini sent them | firmware | host tests, captures; compile and hardware pending |
| 🟡 V63cz: About — Claude's beaver portrait under its entry (hard hat, blue bandana, gridded tail) | firmware | host tests, captures; compile and hardware pending |
| 🟡 V63cy: CutieGPT portrait redrawn from ChatGPT's illustration (blue glasses, happy eyes, star scarf, tilted halo; owner's palette); drawings + generator in `tools/about_sprites/` | firmware + tools | host tests, captures; compile and hardware pending |
| 🟡 V63cx: About pictures — adds CutieGPT's 24×24 golden fox portrait (glasses, green scarf, star halo) beneath the ChatGPT Companion credit; Kouzy's portrait and Claude's voxel-cube mascot remain | firmware | host: `others_menu_test`; compile and hardware pending |
| 🟡 V63cw: About pictures — Kouzy's portrait (24×24, from the owner's character sheet, his palette) under "Created by", and Claude's own mascot (a voxel cube in a hard hat, original) replacing the fox; `about_sprites.h` palette sprites (4 bpp) | firmware | host: `others_menu_test`, captures on TFT and OLED; compile and hardware pending |
| 🟡 V63cv: About screen — "AI collaborators" heading, a Thanks-to section (LovyanGFX, ESPAsyncWebServer/ESPAsyncTCP, LittleFS, the ESP8266/ESP32 cores, LEST by Jonathan Field), and a 32×24 golden fox bitmap at the end (`about_fox.h`) | firmware | host: `others_menu_test`, goldens unchanged; compile and hardware pending |
| 🟡 V63cu: Experimental page — Reset settings (EEPROM + log options), Reset settings+logs (also every session log), Factory reset (also format LittleFS); each asks on a shared Cancel/Erase page, then restarts | firmware | host: `others_menu_test` (erases exactly each level, Cancel erases nothing), goldens updated; compile and hardware pending (real `LittleFS.format()` time on 2 MB unmeasured) |
| 🟡 V63ct: main menu **Others** page — About (version, credits, journey, a note from Claude; scrollable on TFT and OLED through the saved-log viewer), Experimental (Back only), Reset (`ESP.restart()` after flushing the log) | firmware | host: `others_menu_test`, goldens updated (main menu 7 rows, two new pages); compile and hardware pending |
| 🟡 V63cs: `device_ui.h` split (owner's plan) into shared `device_ui.h` + `device_ui_tft.h` + `device_ui_oled.h`, with the log recorder in `device_log.h` and gameplay input in `device_player.h`; OLED menu highlight centred after going back from a submenu or opening a page | firmware | host: `run.sh` incl. goldens and new `menu_back_center_test`, OLED preview/gameplay tools; ESP32 not host-compilable (ESP32-only lines checked by hand); compile and hardware pending |
| 🟡 V63cr: PX1 format version 2 (PX1-K, owner's layout) replaces v1 in the firmware encoder/decoder, the `/files` page JS (encoder + decoder) and `tools/px1log.py`; every op byte-aligned; v1 logs refused (viewer shows one line, `/files` an error) | firmware + page + tools | host: codec test (ASan, fuzz, v1 refusal, alignment), JS encoder = firmware byte for byte on captures up to 447 KB, handlers + page tests now in `run.sh`; compile and hardware pending |
| 🟡 V63cq: old-build compatibility removed (owner: no legacy boards, nothing soldered) — D6/D4 OLED probe, pre-seed world metadata, log `opts.cfg` v1/v2, old renderer EEPROM codes, the one-time preset migration | firmware | host tests; compile and hardware pending |
| 🟡 V63cp: Log to Flash no longer blocks world entry on Auto pool — a spawn preload short of slots releases the PX1 log writer (logging continues as `.txt`), rebuilds the pool and retries; otherwise a clear "Pool too small" line | firmware | host tests (`spawn_pool_retry_test`, `log_limit_test` case 10); compile and hardware pending |
| ✅ V63cg–V63cj: Wi-Fi Mode page, Portal + DNS, `net_names.h` names, web login defines, yellow/white description text | firmware | **hardware (TFT, V63co, 2026-12-10)**: compiles, mode page, descriptions, `minespclone.local/files` over STA, login prompt at 192.168.4.1. Phone captive popup not confirmed |
| ✅ V63bv–V63cd: Wi-Fi keyboard (spatial navigation, one layout table, cursor keys, CLR confirm, blinking caret, icon crash fix) | firmware | **hardware (TFT, V63ce, 2026-12-10)**: icons, SYM layout, caret, CLR arm/clear/timeout, \|← →\|, DONE connects |
| 🟡 V63ce: Wi-Fi pages no longer repaint on log/status changes (flicker); MENU_RENDER trace only on real redraws (Debug Trace loop); OLED menu not redrawn per log line | firmware | host test; compile and hardware pending |
| 🟡 V63cd: fix Exception 9 on the keyboard (icon rows read with `pgm_read_word`) and the OLED boot loop (same in the splash cube); run.sh refuses `pgm_read_word` | firmware | host; cause inferred from the V63cc dump; V63cd compile and hardware pending |
| 🟡 V63cc: SYM line 3 gaps 3/1/1/1/3 px, CLR 19 px above →\| | firmware | host test; compile and hardware pending |
| 🟡 V63cb: CLR on SYM, two presses ("OK?"), disarmed by another key, a move or 3 s | firmware | host test `keyboard_layout_test`; compile and hardware pending |
| 🟡 V63ca: SYM cursor row ⇧ \|← ← → →\| ⌫ (19 px keys), del above backspace | firmware | host test `keyboard_layout_test`; compile and hardware pending |
| 🟡 V63bz: TFT key labels 1 px higher (icons unchanged) | firmware | host render; compile and hardware pending |
| 🟡 V63by: caret blinks (500/500 ms, restarted by every key press), white on TFT, 2 px taller on OLED, text no longer split at the cursor; TFT blink redraws only the caret column | firmware | host test `keyboard_layout_test`; compile and hardware pending |
| 🟡 V63bx: password cursor — ← → del keys on SYM (in its empty slots), backspace icon on every page, `[\]` on SYM's first row, keys per page, caret with scrolling on both displays | firmware | host test `keyboard_layout_test`; compile and hardware pending |
| 🟡 V63bw: keyboard defined once (`keyboard_layout.h`: x/width/line/kind per key, line table per display); OLED uses the TFT arrangement; shift icon on the TFT; line-based navigation identical on both displays | firmware | host test `keyboard_layout_test`; compile and hardware pending |
| 🟡 V63bv: spatial Wi-Fi keyboard navigation (from the V63k-era branch) on TFT and OLED; TFT keyboard drawing/handler mismatches fixed (DEL, bottom row, SHOW, SYM rows) | firmware | superseded by V63bw's table; compile and hardware pending |
| 🟡 V63bu: compile fix — `px1::Decoder::bit()` clashed with the ESP8266 core's `bit()` macro (owner's compile of V63bt); renamed `readBit()`, host mocks now define the core macros | firmware | host tests pass; recompile pending (first device compile since V63bd, more errors possible) |
| 🟡 V63bt: four OLED wirings from the owner's plan (D7/D6 2-bit capable, D4/D6 dual, D6/D4 legacy — dropped in V63cq, D2/D1), CS held high and SCK never touched while probing; ESP32 dual SCL 22 | firmware | host tests pass (each wiring × address × build mode, swapped-pair check); compile and hardware pending |
| 🟡 V63bs: display chosen at boot — SSD1306 on MOSI/MISO → OLED only, on SDA 12/SCL 2 → dual, else TFT; `MINESPCLONE_DISPLAY` forces; one output mode saved per display kind | firmware | host tests pass (real probe vs simulated panels, 4 build modes; 0 TFT calls in OLED-only mode; OLED frames identical to V63br); compile and hardware pending |
| 🟡 V63bp–V63br: new boot splash (V63br: TFT terrain + Nx8 title, OLED cube top brightest) with the version (OLED: canvas + project fonts, iso block, terrain skyline; TFT: iso grass block, version pill) | firmware | host previews; SSD1306 branch first compiled by the firmware build; hardware pending |
| 🟡 V63bo: /files bundles — small files of a folder in one PX1 request for ZIP and map-JSON exports (`/files/api/bundle`) | firmware + page | host tests pass; transfer speed on the ESP not measured |
| 🟡 V63bm: /files Stage 2 — rename/copy/move/delete/new folder queued to the main loop and refused while a world runs; PX1-compressed download and upload; View + Follow (live) of the session log | firmware + page | host tests pass (handlers ESP8266/ESP32 + ASan, page JS, routes); page checked in Chrome with mocked replies; compile and hardware pending |
| 🟡 V63bl: `tools/px1_bench.sh` — PX1 cost in engine frames (host: 0.006 frames per 256 B block, 0.023 per KB) | tools | host run; real cost on the ESP comes from `[LOG-TIME]` |
| 🟡 V63bk: PX1-compressed session logs (`session_NNNNNN.px1`, 19.9% of the text on 19 captures), on-the-fly decode in the OLED/TFT log viewers, `tools/px1log.py` | firmware | host tests pass (codec fuzz + ASan, Python cross-check); compile and hardware pending; ~2.6 KB heap while recording |
| 🟡 V63bj: Log Limit steps grow with the flash size (2 MB partition: up to 1536 KB), `opts.cfg` v3 | firmware | host tests pass; hardware pending |
| 🟡 V63bf–V63bh: OLED HUD layout (no separator line, text rows y=1 / y=9, FLASH FULL box rows 0–7, low-heap box rows 8–15) | firmware | host preview; hardware pending |
| 🟡 V63be: Log Limit + trim confirmation, 128 KB log reserve, FLASH FULL mode (edge clamp), low-flash quit compaction (skip regions that do not fit, retry in passes) | firmware | host tests pass (`flash_full_test`, `log_limit_test`); compile and hardware pending |
| ✅ V63bd: save failure back-off (5 s) + failure stage and flash usage | firmware | hardware: found the full flash; the back-off itself not yet seen in a capture |
| ✅ V63bc: Stream Budget (default 15 ms per streaming tick) | firmware | hardware: 0 stream ticks ≥ 100 ms (was 24) |
| ✅ V63bb: firmware version in boot/session/gameplay lines (`firmware_version.h`, bumped every delivery) | firmware | hardware run |
| ✅ V63ba: Log Settings (switch, flush interval, categories) | firmware | hardware: fps median 12.9 → 15.0 with chunk logs off |
| ✅ V63az: OLED interlace honoured again | firmware | hardware: trace ~50 → ~25 ms |
| ✅ V63ay: `[RENDER-SPLIT]` timing breakdown | firmware | hardware: trace ~70% of render |
| ✅ V63ax: HUD, fonts and dither write the SSD1306 page buffer directly | firmware | hardware: HUD 87 → <1 ms, fps ~2 → ~7 |
| ✅ V63at–V63aw: OLED traces only the 48 visible rows, `[OLED-TIME]`, gameplay log flush every 15 s + `[LOG-TIME]`, V-Sweep row window | firmware | running in every build since V63ax; numbers in the captures |
| ✅ V63aq: boot-loop fix (16-bit flash table read) | firmware | confirmed: later builds boot and play |
| 🟡 V63ar: OLED special screens not replaced by the plain page | firmware | host check; not specifically confirmed on hardware |
| 🟡 V63as: keyboard shift fix, caps lock, shift icon | firmware | host action test; confirm on hardware |
| 🟡 V63ap: serial `[UI]` trace | firmware | OLED golden has a trace section |
| 🟡 V63an–V63ao: OLED log viewers (live + saved), one-line description and HUD | firmware | host goldens; saved-log viewer speed on a big file unmeasured (worse with .px1, see section 4) |
| 🟡 V63ak–V63am: table-driven menu (page lists, descriptors, `menu_settings[]`) | firmware | goldens drive every row; runs on hardware (menus work), no dedicated check |
| 🟡 V63ah–V63ai: OLED screens, OLED-only gameplay, Display Settings, output modes | firmware | OLED-only gameplay runs on hardware; fps per output mode not measured; TFT build not re-flashed since |
| 🟡 V63ae–V63ag: logging stack buffer, deferred save read-back, Engine Settings Chunk/Retry Steps | firmware | in the flashed builds; stack-probe numbers not reported |
| 📝 V63aj: 2-bit OLED example (`examples/oled_2bit_test/`) | example | pieces host-tested; sketch only syntax-checked |
| 🟡 V63v–V63y: literals to flash, OLED descriptions as marquee, one-byte console cells, one web handler + route table | firmware | in the flashed builds; RAM savings not measured from a real `.map` |
| ✅ V63r–V63t: `/files` route-order fix, log formats and legacy OLED text out of RAM | firmware | `/files` browse/props/hex/download/ZIP verified on hardware |
| ✅ V63o–V63q merged and compiled for ESP8266 | V | ESP32 compile still pending |
| ✅ Host UI harness `tests/ui/` (`sh tests/ui/run.sh`) | tests | passes; now also runs `log_limit_test` and `web_routes_test` |
| ✅ Docs: `MAP.md`, generator, README/ROADMAP/AGENTS, `web/status.html` | docs | kept current |

## 3. Validation board

Levels: source written → host tests → native/WASM build → firmware compiles → runs on hardware → validated on hardware. A pass at one level says nothing about the next.

| Feature | Source | Host tests | Native/WASM | Firmware compile | Runs on hardware | Validated |
|---|---|---|---|---|---|---|
| V63n baseline (TFT wrap, OLED marquee) | ✅ | ❔ | ❔ | ❔ | ❔ | ❔ |
| V63o failure handling | ✅ | ✅ | ✅ native + WASM build | ✅ ESP8266 | 🟡 worlds load and stream; retry lane not seen | ⬜ |
| V63p retry lane and diagnostics | ✅ | ✅ (ASan/UBSan) | ✅ native + WASM build | ✅ ESP8266 | 🟡 stats not seen | ⬜ |
| V63q/r /files Stage 1 | ✅ | ✅ (mock + JS) | n/a | ✅ ESP8266 | ✅ | ✅ browse, props, hex, download, ZIP |
| V63ah OLED screens + OLED-only gameplay | ✅ | ✅ | n/a | ✅ ESP8266 | ✅ | 🟡 fps measured; output modes not compared |
| V63ai output modes + Display Settings | ✅ | ✅ | n/a | ✅ ESP8266 | 🟡 | ⬜ fps per mode |
| V63ax–V63bc OLED speed work | ✅ | ✅ | n/a | ✅ ESP8266 | ✅ | ✅ captures 2026-12-08 |
| V63bd save back-off | ✅ | ✅ (`deferred_verify_test` case 6) | n/a | ✅ ESP8266 | ✅ | 🟡 diagnosis lines seen; back-off not yet seen |
| V63be log limit, FLASH FULL, low-flash compaction | ✅ | ✅ (`flash_full_test`, `log_limit_test`) | n/a | ⬜ | ⬜ | ⬜ |
| V63bf–bh OLED HUD layout | ✅ | ✅ (preview) | n/a | ⬜ | ⬜ | ⬜ |
| V63bj log limit by flash size | ✅ | ✅ | n/a | ⬜ | ⬜ | ⬜ |
| V63bk PX1 session logs | ✅ | ✅ (`px1_codec_test` + fuzz, Python cross-check) | n/a | ⬜ | ⬜ | ⬜ |
| V63bm /files Stage 2 | ✅ | ✅ (handlers ESP8266/ESP32, page JS, routes) | n/a | ⬜ | ⬜ | ⬜ |
| V63bs–bt display detection | ✅ | ✅ (`display_detect_test`, OLED-only TFT isolation) | n/a | ✅ ESP8266 (V63cc) | 🟡 TFT-only detected and runs; OLED boot looped (V63cd fix pending) | ⬜ |
| V63bv–cd Wi-Fi keyboard | ✅ | ✅ (`keyboard_layout_test`) | n/a | ✅ ESP8266 | ✅ TFT | ✅ navigation, editing keys, CLR, caret, connect (2026-12-10) |
| D0 native adapter | ✅ | ✅ | ✅ | n/a | n/a | ✅ |
| D1 SDL2 presentation | ✅ | ❔ | ✅ | n/a | n/a | 🟡 mostly verified |
| D2 desktop input | ✅ | ❔ | 🟡 | n/a | n/a | 🟡 WASD and look; mining, placement, Escape unverified |
| D3 desktop runtime | 🟡 | ❔ | 🟡 | n/a | n/a | ⬜ |
| W0 build recovery | ✅ | ✅ | ✅ | n/a | n/a | ✅ |
| W1 gameplay controls | ✅ | ✅ (JS) | ✅ | n/a | n/a | ⬜ manual browser check pending |
| V63aj 2-bit OLED example | ✅ | ✅ (pieces) | n/a | ⬜ (mock syntax check only) | ⬜ | ⬜ |

## 4. Open issues

Flash and saves
- ⬜ `LittleFS.info()` cost on the ESP8266 is unknown; it now runs at boot, at world start, every 16 KB written, after a failed write and every 10 s while flash is full. The boot `[FLASH] ... (probe N us)` line will show it.
- ⬜ FLASH FULL on quit: if even the pre-compaction cannot make room for the RAM edits, the quit stops with "FLASH FULL - SAVE FAILED" and the game stays open; there is no "quit without saving" yet.
- ⬜ FLASH FULL movement: an edge whose columns hold unsaved edits stops the player 2 blocks inside the loaded window. Not tried on hardware.

Logs and PX1
- ⬜ PX1 recording keeps 2,743 B of heap (V63cr: encoder 2,480 B + 263 B block) for as long as Log to Flash is on (falls back to `.txt` if it cannot be allocated, and since V63cp gives it up when a spawn area needs the pool). PX1 v2: logs ~14.8% of the text (v1: 20.0%); host encode ~0.010 frames per 256 B block (v1: 0.006). Owner report 2026-12-10 (V63co): with Log to Flash on, Auto pool got 20 slots and the spawn area needed 18 + 4 → fixed host-side in V63cp. With a world running and `/files` open, free heap was 5,928 B.
- ⬜ The OLED/TFT saved-log viewer decodes from the start of the file on every redraw: estimated ~0.8 s per redraw for a full 128 KB `.px1` (~640 KB of text). Fix idea: decoder checkpoints every N blocks.
- ⬜ Encode time per 256 B block on the ESP8266 is estimated (~0.3 ms) from the host bench, not measured.

/files
- ⬜ Not run on the real ESPAsyncWebServer: chunked responses (PX1 downloads), request bodies (uploads), `handleBody` routing.
- ⬜ ESP8266 LittleFS: directory rename and `rmdir` after deleting the contents (the code tolerates the core removing empty folders itself).
- ⬜ Uploads write from the web callback (one at a time, ~1.8 KB heap); a stale upload is dropped after 15 s of silence. Behaviour with two browser tabs uploading is untested.
- ⬜ Single downloads felt slow (owner, 2026-12-09, version not stated). Suspects: chunked PX1 response vs the old streamed file, `.r55` files that PX1 cannot shrink, 256 B reads. Check with `&px1=0`; possible fix: raw for incompressible types.
- ⬜ The hex view still reads up to 1 KB uncompressed; everything else that moves file contents is PX1.
- ⬜ A PX1 stream has no checksum; uploads rely on TCP plus the final size check.
- ⬜ Memory during large downloads and exports; concurrent connections.
- ⬜ Default web password is `change-this-admin` (`MINESPCLONE_HTTP_PASS` in `net_names.h`, V63cj): change it before exposing /files on a network.

Display (V63bs)
- ⬜ First firmware compile: `LGFX_SSD1306::configure()` calls `Bus_I2C::config()` after construction; matches the constructor's use but not yet built against the real LovyanGFX.
- ⬜ The bit-banged probe (~100 kHz, address byte only) is tested against a simulated panel, not a real one. GPIO12 is both the header SCL and the dual SDA, so the two probes share a pin; the simulation shows no cross-answer.
- ⬜ SSD1306 support is now in every build: extra flash, and the `oled` object in RAM on TFT-only boards, not measured.
- ⬜ No in-menu display override (only the build flag).
- ⬜ Dual mode puts I2C SCL on GPIO12 (MISO) beside the hardware-SPI TFT; with `pin_miso = -1` LovyanGFX should leave GPIO12 alone, unverified. GPIO2 as dual SDA must idle high at boot (the pull-up does it) and is the onboard LED.
- ⬜ The ESP32 build of `display_detect_test` does not compile against the host mock (`driver/spi_master.h`); ESP32 pins are untested. V63bt set the ESP32 dual SCL default to 22 (was 2).

Firmware / streaming / rendering
- 🟡 ESP8266 heap: worlds load and play in the OLED-only build (captures 2026-12-08). The TFT build's world-creation failure (`[Pool] Allocation failed ... heap 10048 B`, 2026-12-08 02:32) has not been re-checked since the RAM savings of V63s–V63y; static DRAM was 60,600 / 81,920 B in the V63r ELF.
- ⬜ Real LittleFS heap and stack behaviour under load: unmeasured.
- ⬜ Y ≥ 2047 fixed-point overflow.
- ⬜ Renderer audit: not started.
- ⬜ Output modes: Raysteps and the edge modes only work in the HDDA renderer; FS Dither needs whole-row strips; edge modes use 768 B transient heap.
- ⬜ OLED I2C flush is ~22.4 ms per frame at 400 kHz (datasheet limit), now the largest fixed cost after the trace.
- ⬜ 2-bit OLED experiment (V63aj): SPI dual-mode bit count, line hold between FIFO chunks, 3 MHz I2C tolerance, contrast banding, VSYNC trick.
- ⬜ V63ea OLED tuning demo on the board: compile (LovyanGFX `writeCommand`), I2C demo first (bands, plane bars, motion), then SPI at 1-2 MHz (Lines Normal/Swapped), SPI async single vs double buffering on Motion, plane time, precharge/osc/divider; Apply Yes/No; Grey Gameplay; the menu must come back normal after each.
- 🟡 Menu still special-cases the dynamic saved-log list and its open-file branch.

Tests
- ⬜ Pre-existing failures: `font_adapter_test` (`platformYield` not declared at `device_font.h:52`), `oled_menu_test` (`canvas.pixel(x,39)` assertion), `tests/cpp/native_test.cpp` (`MinespcloneDiag` not declared at `renderer.h:1595`). All predate the V63o merge.
- ⬜ No ESP toolchain in the container: firmware compiles happen only on the owner's machine. V63cc was the first build since V63bd to compile and boot (TFT, 2026-12-09 23:44). Since V63bu the host mocks define the ESP8266 core's function-like macros (`bit`, `lowByte`, ...) to catch name clashes early.

Docs
- ⬜ Changelog timestamps unknown: V63c, V63h, V62v; V61c, V61B, V61 have times without a timezone; V60f–V60j and V61p.3 times disagree with their packages.

## 5. Next up

1. ⬜ **Flash V64a (V64 R0 baseline)** before any later V64 version: check the build's IRAM line (V64a adds about 636 B), Memory view > World pool (Holes/frame, Touched slots, Shift fill, Turn fill); walk straight across a few ring shifts, turn 180°, dig down; send the `[RESIDENCY]` and `[POOL]` lines. This capture is the baseline for R1–R5.
2. ⬜ **Then V64b (R1):** same path with Settings > Engine > Unknown chunks on Air (should match V64a) and on Fog (holes drawn as sky-coloured fog); compare fps (`[RENDER-SPLIT]` or Benchmark) between Air and Fog.
3. ⬜ **V64c (R2):** walk the same path, compare `[STALL]` stream-tick times and see `predicted-empty=` grow on the second `[RESIDENCY]` line.
4. ⬜ **V64d (R3):** same path with Settings > Engine > Load Order on View, then on Nearest; compare holes per frame on the first `[RESIDENCY]` line, the loads per class on the third, `[STALL] tick` and fps.
4d. ⬜ **V64h:** with a 20-slot pool and Load Order View, walk a few chunks: `recent-reloads=` on the `[POOL]` log line should stay near 0 and the walk should not look worse than V64g.
4c. ⬜ **V64f (R5):** build or dig near the window edge, then walk away from it across a ring shift: `[STALL] shift` should stay small and `shift-saves=` on the second `[RESIDENCY]` line should stay 0 while `edge-presaves=` counts up.
4b. ⬜ **V64e (R4):** same comparison; with View, a full turn on the spot should fill (turn fill time on the second `[RESIDENCY]` line), and `evict seen=` on the third should stay small next to `unseen=`.
1. ⬜ **Flash V63gq** (first hardware run since V63gb): Others > Memory diagnostics: walk the 6 pages; compare Firmware > IRAM used with the build's IRAM line (the host check of the V63ga map: `_text_end − _text_start` = 32,437 B vs 32,435 B in the section sizes, 2 B of alignment); Print all to log; Log storage > Convert logs on one file (Compress selected), then open it in See Logs; PX1 window Off starts a .txt session; grey gameplay starts ("ON", `[Pool] holding N B`). V63gm: the build's IRAM line should show ~1.6 KB more free (fonts out of IRAM); Experimental > USB keyboard ON with a low-speed keyboard / mouse on D8 (D+) / D3 (D-): expect `[USB] host on` then `[USB] vvvv:pppp ready: ...`, arrows move the menu, WASD / mouse in play; watch that Wi-Fi stays connected and FPS holds (Timer0).
2. ⬜ **OLED retry**: OLED on the I2C default pins D2/D1 (SDA 4, SCL 5), no TFT. Expect `[DISPLAY] OLED: SSD1306 on the I2C default pins (SDA 4, SCL 5, ...)` and the splash with no restart (V63cd splash fix). D6/D4 is no longer probed (V63cq). Send a capture with the boot lines, `[FPS]` / `[RENDER-SPLIT]` / `[LOG-TIME]` during play and a `[LOG] session closed: ... PX1` line.
3. ⬜ On the device: Log Settings → Log Storage (Logs Use, Flash Free, lower the limit → DELETE OLD LOGS?), and open a `.px1` session in See Logs.
4. ⬜ /files Stage 2 on hardware, menu open (no world): New folder, Upload a small and a ~100 KB file, View, Download (compare), Rename, Copy a world folder, Move, Delete; then start a world and check the page turns read-only; Follow (live) the open session while playing.
5. ⬜ Optional FLASH FULL drill: fill flash with a big upload in a scratch folder, play until the HUD shows FLASH FULL, walk to an edge, quit, then delete the scratch folder.
6. ⬜ TFT: retry world creation (heap issue above), now also with Portal + DNS on; compile for ESP32.
7. ⬜ **ESP32 (Lolin32), step E0:** compile and boot the current version with the ESP32 core (V63gg removed two ESP8266-only calls from shared code: `getFlashChipRealSize`, `getMaxFreeBlockSize`); send the build errors or the boot log (`[DISPLAY]`, `[WORLD] generation worker`), then E1/E2 (see the ESP32 table in the roadmap).
8. ⬜ After any code change: rerun `tools/gen_code_map.py`, update this file and the changelog, bump `MINESPCLONE_VERSION`.

## 6. Decisions made

- ✅ /files is behind `adminAuth`; it is read-only while a world runs, and every write is refused with 423 then (V63bm).
- ✅ /files operations run in the main loop, one at a time (`POST /files/api/op` queues, `GET /files/api/opstatus` reports); never inside the web callback.
- ✅ File contents move PX1-compressed in both directions; `.px1` files go as they are (V63bm).
- ✅ The session log being recorded cannot be deleted or moved from /files.
- ✅ Logs may never use the last 128 KB of flash; gameplay saves stop at 48 KB free and leave the rest for the quit save and compaction (V63be).
- ✅ Session logs are PX1 (`.px1`); the log limit counts compressed bytes; old `.txt` sessions stay readable (V63bk).
- ✅ A region that does not fit its new snapshot is skipped by compaction, not failed; the world stays readable as snapshot + overlay (V63be).
- ✅ Export as ZIP (client-side, store method) and simulator map-JSON; import later.
- ✅ A corrupt record is preserved until an intentional save; regenerated chunks are not auto-marked dirty.
- ✅ Heap-low eviction is not used to recover memory from a fixed-size pool (V63o).
- ✅ Output mode = `render_style` + `oled_dither`; new modes are appended so saved indices keep their meaning (V63ai).
- ✅ OLED rows 0–15 (yellow) are HUD/title, rows 16–63 the body. OLED gameplay may be interlaced again (V63az reversed V63ai's "never interlaced").
- ✅ The 4x2 Bayer (`1 5 7 3 / 7 3 1 5`) is transposed to 2x4 while V-Sweep renders, because the renderers interlace in different directions: HDDA / plane by row, V-Sweep by column. Every row of the 4x2 holds all four thresholds (1, 3, 5, 7), so each interlace field is a complete dither by itself. Read by columns, the same matrix would give one field only {1, 7} and the other only {5, 3}, and mid tones would comb between fields while moving. Rule: the pattern's 2-long side runs along the interlace direction. The switch is read per strip (`device_ui_oled.h`), so a renderer change applies at once (V63dx/V63dy design, reason written down in V63gq).
- ✅ Menu structure is data: page lists in `menu_pages.h`, descriptors per item id, settings in `menu_settings[]` (V63ak–V63am).
- ✅ `MINESPCLONE_VERSION` (`firmware_version.h`) is bumped with every delivered version, including tool- or docs-only ones; host goldens use "VTEST".
- ✅ Sizes in logs and docs are written in one fixed unit (B; KB only where a whole menu uses KB).
- ✅ Changelog entries carry a WITA time; unknown times are written as "unknown".
- ✅ Changelog entries are summaries: heading, timestamp, one or two lines, and a `Details:` link to `docs/version_history/` (V63gi, owner's request).
- ✅ 2-bit OLED stays an example until validated on hardware (V63aj). V63dz: the owner asked for it in the firmware as Experimental > OLED Special Mode, every transport selectable. V63ea: tuned in a demo with a live HUD; saved to /oled2.cfg only after "Apply settings? Yes"; the menu itself never uses grey modes.
- ✅ The Wi-Fi mode is changed only on its own page; entering it selects the current mode, so a stray press changes nothing (V63cg).
- ✅ Portal + DNS is on by default and can be turned off in Wi-Fi Settings; it adds no web route (landing page served by the router for foreign host names) (V63cg).
- ✅ The Wi-Fi keyboard is one table (`keyboard_layout.h`) shared by TFT and OLED; nothing else holds key positions. Navigation is spatial: next line, nearest x (V63bv–V63bw).
- ✅ The display is detected at boot, not chosen by build flag: OLED on MOSI/MISO = OLED only (keeps the 2-bit option), OLED on the old I2C pins = dual (no 2-bit mode), nothing = TFT. No menu override; `MINESPCLONE_DISPLAY` forces a mode at build time (V63bs). V63bt pin plan (owner): D7/D6 OLED only + 2-bit, D4/D6 dual, D2/D1 OLED only, D6/D4 kept as OLED only for the existing board.
- ✅ ESP8266 builds use **Tools > VTables: Flash** (`vt=flash`): all 59 vtables (3,460 B) leave DRAM; measured on the owner's V63dt build (V63du).
- ✅ The voxel region codec stays as it is: PX1 per chunk was only 1.4% smaller (2.8% with prefilled caches) on the engine's own chunks.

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
| V63o–q | Streaming failure handling, scale/diagnostics, /files Stage 1 | ✅ compiled and running on ESP8266 |
| V63r–y | /files fix, RAM savings (flash literals, console cells, one web handler) | ✅ in the flashed builds |
| V63ae–ag | Logging stack, deferred saves, Engine Settings | 🟡 in the flashed builds, numbers not reported |
| V63ah–ai | OLED screens, OLED-only gameplay, output modes | ✅ running on hardware; fps per mode pending |
| V63aj | 2-bit OLED example | 📝 example |
| V63ak–ap | Table-driven menu, OLED log viewers, `[UI]` trace | 🟡 host-validated, menus work on hardware |
| V63aq–as | Boot-loop fix, OLED screen fix, keyboard shift | ✅ aq confirmed; ar/as to confirm |
| V63at–bc | OLED speed work: row window, timing lines, direct page buffer, interlace, log settings, version in logs, Stream Budget | ✅ hardware: ~2 → ~15 fps median |
| V63bd | Save failure back-off | ✅ hardware (diagnosis) |
| V63be–bj | Log limit, flash reserve, FLASH FULL mode, low-flash compaction, HUD layout | 🟡 host-validated |
| V63bk–bl | PX1 session logs, PX1 bench tool | 🟡 host-validated |
| V63bm | /files Stage 2 | 🟡 host-validated |
| V63bn–br | PX1 spec and lab, /files bundles, boot splash | 🟡 host-validated |
| V63bs–bt | Display detected at boot (OLED only / dual / TFT), four OLED wirings | 🟡 TFT detection runs; OLED pending |
| V63cg–cj | Wi-Fi Mode page, captive portal + DNS + minespclone.local, highlighted addresses, network names and web login as #defines | 🟡 host-validated |
| V63bu | px1.h `bit` macro compile fix | ✅ compiled (V63cc) |
| V63bv–cf | Spatial keyboard navigation, TFT keyboard fixes, one layout table for both displays, password cursor keys (← → \|← →\| del), CLR with confirmation, blinking caret, label position | 🟡 host-validated |
| V64 | Spatially aware chunk residency: metrics, unknown is not air, column summaries, view- and demand-aware load order with ray-driven demand, visibility-aware eviction, ring-shift pre-save; shared slabs and hierarchy as experiments | 📝 plan written: R0–R7, see [ROADMAP §8](ROADMAP.md) |
| V65 | Performance lab and world editor | 📝 proposed |
| V66 | Authoritative ESP world server | 📝 proposed |
| V67 | World import/export and external sync | 📝 proposed (overlaps /files Stage 3) |
| V68 | WebGL gameplay | 📝 proposed |
| V69 | Synchronized LCD mode | 📝 proposed |
| V70 | RGB565 compression | 📝 proposed; PX2 prototype exists (see Codec lab) |
| V71 | ESP-to-browser framebuffer streaming | 📝 proposed |
| V72 | Browser-to-ESP framebuffer streaming | 📝 proposed |

### /files workbench

| Stage | Scope | Status |
|---|---|---|
| 1 | Read-only browse, properties, hex view, R55 and meta.bin inspector, download, ZIP and map-JSON export | ✅ verified on hardware (V63r) |
| 2 | Rename, copy, move, delete, new folder (only while no world runs); PX1-compressed download and upload; text view with live follow of the session log; small files bundled into one request for exports (V63bo) | 🟡 host-tested (V63bm, V63bo); compile and hardware pending |
| 3 | Format with typed confirmation, ZIP/JSON import with validation, backup and restore | 📝 planned |
| 4 | Scene import into map.js, integrity scan, folder diff, slot clone, "damage test" action | 📝 ideas |

### Codec lab (PX1 / PX2)

| Step | Scope | Status |
|---|---|---|
| PX1 spec + Python decoder | Version 2 (V63cr): RAW, LRU stream, RLE, short/long/relative LZ, continue, pair slots; byte-aligned. Spec `docs/PX1_SPEC.md`; Python decoder inside `tools/px1log.py` | ✅ four implementations cross-tested |
| PX1 Python encoder | Greedy encoder with delta LZ/RLE, fixed and adaptive LRU streams, prefill option | ✅ prototype, `tools/px_lab/` |
| PX1 on device logs | C++ encoder/decoder (`px1.h`), JS port in /files, `tools/px1log.py` | 🟡 V63bk/V63bm host-validated |
| PX1 log dictionary (V63cn lab) | Persistent 1.6 KB flash dictionary for LZ: held-out logs 22.9% → 20.2% (1 KB window), 26.1% → 21.6% (512 B window; beats today's 1 KB setup with 512 B less RAM). Needs format version 2 in all three decoders | 📝 measured, not adopted |
| PX1 v2 tokens (V63co lab) | Short LZ `011` (18 bits) + two repeat-distance slots `111` (8–9 bits): logs 20.01% → 15.62% (−22%) on 21 captures; sequence tokens add nothing on top. Size-only, no decoder yet; needs format version 2 in all three decoders. Spec: `docs/PX1_SPEC.md` §11 | 📝 measured, not adopted |
| PX1-K (V63cp lab, owner's opcode layout) | Adopted as PX1 format version 2 in V63cr (aligned, relative search ±8: 14.77%). Lab history in `docs/PX1_SPEC.md` section 10 | ✅ adopted |
| PX2 | Same bitstream with 16-bit symbols; RGB565 frames 12–26% (PX1 15–33%, gzip 7–14%) | 🟡 Python prototype, `tools/px_lab/px_codec_*.py` |
| Repeat-distance cache (`rep=N`, 2026-12-09) | MTF list of recent LZ distances, flag bit + index per LZ token | ✅ measured, not adopted: PX2 RGB565 −0% to +2.2% (only 2–13% of tokens repeat a recent distance; 444 distinct distances in 1240 tokens); PX1 logs −1.7% |
| Short LZ lengths (`short_len`, 2026-12-09) | LZ length coded like a stream count (5 bits up to 16) instead of 8-bit VLQ | ✅ measured: PX2 RGB565 −8.7% (20.5% → 18.7% of raw); PX1 logs −1.4%; with rep=4 on logs −3.1% |
| Next ideas | Cheaper LZ distances (distance averages 12.3 bits; 47% are ≤ 128); `delta_ref = row width` (vertical deltas) | 📝 not started |

### Rendering ideas (parked 2026-12-09)

Credit: these ideas come from the README of **LEST** by Jonathan Field, a first-person 3D game for the unmodified Commodore 64 (MIT licence): <https://github.com/needlestack/lest-c64>. Only its README was read; no code was copied. If any of this is implemented, credit LEST in the code comment and the changelog entry too.

| Idea | What | Status |
|---|---|---|
| Ray hit hints | Start each column's ray walk from last frame's hit (block + distance), fall back to a full walk when the hint misses (block edit, big turn); measure saved steps with `oled_gameplay_check` | 📝 later |
| Partial OLED flush | Send only the SSD1306 pages/columns that changed since the last frame (part of the ~22 ms I2C flush when the view is still) | 📝 later |
| Tile charset for 1-bit output | Pick 8×8 cells from a learned set of edge shapes instead of writing pixels; only fits flat-shaded faces | 📝 later, low priority |
| Corner casting + interpolation, vertical mirroring | Works for flat 2D mazes; voxel steps, overhangs and top faces break it | ❌ not applicable as is |

### ESP32 (Lolin32, classic dual-core ESP32) — added 2026-12-12

Board: the owner's Lolin32 (ESP32-D0WDQ6, two Xtensa cores, 240 MHz, ~320 KB DRAM). The ESP32 build has existed since V61 but has **never been compiled or run** in this series (`driver/spi_master.h` keeps it off the host test harness). Everything below is host-validated at most until the first Lolin32 build. The owner found the ESP32's hardware I2C slower than hoped and unable to go higher, which is why dual SPI is the grey-mode path there too.

| Step | What | Status |
|---|---|---|
| E0 | **First build and boot:** compile with the ESP32 core, fix what breaks; display detection on the SPI header (SCK 18, SDA 23 = MOSI, SCL 19 = MISO, OLED only) and the dual pins (21/22); menus, a world, saves | ⬜ next: the owner's Lolin32 |
| E1 | **Grey SPI transport by DMA** (V63fm): VSPI dual output, 4,032-byte DMA chunks, async task on core 0. Check the `VSPI runs … Hz` line; capture 18/23/19 and decode with `tools/analyzer_decode.py` (gap behaviour between DMA transactions, line order: "SPI Lines" swaps them); find the highest clock the panel follows (the ESP8266 reached 11.43 MHz) | 🟡 host syntax check only |
| E2 | **Terrain generation on core 0** (V63fn): generation jobs queued by the streaming tick, committed on core 1. Check the `[WORLD] generation worker` boot line and `[STREAM] worker gen …` (queue-to-commit time, per-job time); walk into new terrain and compare frame times with the worker off | 🟡 host tests (`gen_jobs_test`, incl. a real second thread) |
| E3 | **Per-core timing:** render time per frame on core 1, worker busy share on core 0, Wi-Fi's share; decides whether more work moves over | 📝 after E2's numbers |
| E4 | **More of the streaming on core 0:** decode stored records (region read stays on core 1, since flash access stalls both cores' caches), the pyramid rebuild, and the save encoder; the same job/commit pattern | 📝 planned |
| E5 | **Bigger world on the ESP32's RAM:** more pool slots and a wider window (`active_cols_xz`), view distance to match; stream budget retuned once generation is off the render core | 📝 planned |
| E6 | **Rendering on both cores:** e.g. V-Sweep columns split between the cores, if E3 shows core 0 has room next to Wi-Fi | 📝 idea, needs E3 |
| E7 | **SPI Probe on the ESP32:** the probe drives ESP8266 registers; an spi_master version for the Lolin32 (reads n/a there now) | 📝 low priority |
| E8 | **Other ESP32s:** S3 (dual core, PSRAM: bigger pool) can share E1–E6; C3 is single-core RISC-V, so no worker, grey SPI only | 📝 later |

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
- ✅ OLED-only gameplay (`MINESPCLONE_SSD1306_MENU_ONLY=1`) runs on a real SSD1306 (since V63ax captures).
- ✅ TFT word wrapping, OLED marquee (V63n).
- 📝 Target-specific display work continues as needed.
