# V63hk — Glass and cactus blocks

**Timestamp:** 2026-12-15 21:30 WITA (UTC+08:00)
**Based on:** V63hj (PR 22, natural texture colours), which is stacked on V63hi (PR 21). Merge 21 and 22 first.

## What changed
- Two new block types take the last free 4-bit ids: **14 Glass** and **15 Cactus** (`BLOCK_GLASS`, `BLOCK_CACTUS`, `BLOCK_COUNT` 14 → 16). Voxels stay 4 bits; a 17th type needs a wider voxel format.
- **Textures** (`renderer.h`, compile-time atlases in flash):
  - Glass, all faces: light frame (palette 22), pale blue pane (25), two white glints (26).
  - Cactus side: vertical ribs (groove 27, body 28, ridge 29) with sparse pale spines (10). Cactus top: dark rim, body, lighter core with a few pale flecks.
  - Palette entries 27–29 were unused by textures; they now hold the cactus greens (36,84,56), (52,110,70), (74,136,88), a cooler green than leaves so the two read apart in the natural palette. Entries 30–31 stay free.
- **Names:** `getBlockName` GLASS / CACTUS (OLED HUD, logs); render lab block palette and map.html material list show Glass and Cactus.
- **Flat colours** (Chunk inspector, map.html, lab diagnostic outputs, firmware TFT Block ID / Shaded / Grid styles, preview.js): 14 glass #c4e6e8 (196,230,232), 15 cactus #346e46 (52,110,70). They replace the inspector's reserve colours for 14 and 15. `style_block_rgb` grows to 16 entries (index `block & 15`); the Block gray style gives glass 235 and cactus 250 (the 13 existing levels are unchanged).
- **Picking them:** key 4 = glass, 5 = cactus, next to 1 cobble / 2 planks / 3 grass: serial console, web controller (new 4:Glass and 5:Cactus hotbar buttons, Digit4/Digit5, `B:4` / `B:5`), USB keyboard (usages 0x21/0x22, `PRESS_BLOCK4` / `PRESS_BLOCK5`), desktop SDL2 and the browser device simulator. The render lab's block palette and middle-click pick already work for every id.

## Not done
- **Transparency:** glass is opaque to rays. Every tracer (HDDA, V-Sweep, plane sweeps) stops at the first occupied voxel, the same as for water and leaves. Seeing through glass needs a "continue past this voxel" path in the IRAM tracers; not attempted.
- **World generation:** no cactus in deserts. Placing it would change terrain for existing generator-7 worlds (chunks not yet saved would come out different), so it needs a new generator version (8) with the old one kept for saved worlds. Left for a later version.
- Cactus does no damage and is solid like other blocks; glass is solid.

## Cost
- Flash: +1,024 B of atlas (2 blocks × 256 B × side and top), +16 B of TFT style colours, a few hundred bytes of hotbar HTML and key handling. `engine.wasm` 261,693 → 262,717 B (+1,024).
- RAM / IRAM: none expected. The atlases and `style_block_rgb` are flash tables; `palette_lut` is the same 4×32 table; no tracer code changed. Not measured on a device build.

## Tests
- `renderlab.html` loads `chunk_inspector.js?v=V63hk` so the new colours are not served from the browser cache.
- JS suite (each test run from `web/`): 26 pass, 18 fail, the same list as V63hj before this change; `diagnostic_palette_test.js` and `chunk_inspector_test.js` pass.
- `tests/ui/run.sh` (bash): passes, including the desktop SDL2 compile (SDL stub gains `SDLK_5`) and `usb_ls_test` with a new check for keys 4 and 5.
- `tests/cpp/native_test.cpp` gets glass and cactus expected atlas pixels, but that test does not build (pre-existing: `millis` not declared). The atlases were checked instead through `labTexture` in the rebuilt `engine.wasm`, and glass and cactus were placed in the lab world and rendered.
- `web/sim.wasm` (browser device simulator) not rebuilt: Emscripten is not installed here. Keys 4 and 5 do nothing there until it is rebuilt with `build-sim.sh`.
- Not compiled for the ESP8266 / ESP32; not run on hardware.
