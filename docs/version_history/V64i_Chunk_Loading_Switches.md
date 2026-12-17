# V64i — Chunk Loading switches: each V64 loading part on or off
**Timestamp:** 2026-12-17 18:35 WITA (UTC+08:00)
The owner asked for a way to turn the new chunk management parts on and off one by one, on the device and in the
render lab's Chunk inspector, so each one can be compared against the V63 behaviour.

## Change
- **One switch per part (`residency.h`):** `res_features`, one bit each, all on by default. A switch that is off
  puts back the V63 behaviour for that part only:
  | Bit | Name | Part | Off |
  |---|---|---|---|
  | `RES_F_DEMAND` | Ray Demand | R3: a ray's first unloaded subchunk ranks as DEMAND | it ranks as view cone / rest |
  | `RES_F_PREDICT` | Predict Empty | R2: sky subchunks above the column summary load as empty | the generator runs |
  | `RES_F_EVICT_VIEW` | View Evict | R4: `evictForLoad()` (unseen / off-cone / clean first) | `evictFarthestSubChunk()`, as Nearest |
  | `RES_F_PRESAVE` | Edge Pre-save | R5: the save queue saves the edge the next shift drops first | round-robin only |
  | `RES_F_COOLDOWN` | Prefetch Pause | V64h: prefetch skips subchunks evicted in the last 6 s | no pause |
  Load Order (View / Nearest) and Unknown chunks (Air / Fog) keep their own settings. With Load Order Nearest the
  demand, eviction and pause switches have no effect, as before.
- **Settings > Engine > Chunk Loading (new page):** Load Order and Unknown chunks move here from the Engine page,
  followed by Ray Demand, Predict Empty, View Evict, Edge Pre-save and Prefetch Pause (On / Off), then Back. The
  Engine page now ends with a Chunk Loading row that opens it (7 rows). New `STATE_MENU_CHUNK_LOADING` (22), traced
  as the Engine stage.
- **Saved at settings byte +25** as `0x80 | bits` (top three bits `100` mark it as written; erased or anything else
  means all on). `CONFIG_EEPROM_BYTES` grows to `sizeof(EngineConfig) + 26`, so the settings resets erase it too.
- **Render lab:** new WASM export `labResFeatures(mask)` (bit 0 Unknown fog, bit 1 Load order View, bits 2..6 the
  five switches; −1 only reads), `lab.resFeatures()` in `lab.js`. The Chunk inspector has a Chunk loading row with
  seven toggle buttons (View order, Ray demand, Predict empty, View evict, Edge pre-save, Prefetch pause, Unknown as
  fog). They read the engine's state on every draw; an older `engine.wasm` without the export greys them out.

## Host benchmark, 20-slot pool, Load Order View (`residency_path_test`, holes per frame)
| Run | walk | turn | back |
|---|---|---|---|
| all on (V64h) | 117.9 | 514.4 | 63.1 |
| Ray Demand off | 794.3 | 1294.3 | 713.7 |
| Predict Empty off | 117.9 | 514.4 | 63.1 |
| View Evict off | 222.8 | 1488.3 | 560.3 |
| Edge Pre-save off | 117.9 | 514.4 | 63.1 |
| Prefetch Pause off | 124.9 | 509.4 | 65.4 |
| all five off | 548.3 | 1413.5 | 585.9 |
| Load Order Nearest | 463.1 | 1766.8 | 632.7 |
Predict Empty and Edge Pre-save do not change holes: they save generator time and shift-time flash writes, which
`[STALL]` shows on the board. With all switches on, every baseline number is the same as V64h.

## Tests
- `residency_path_test`: `featureSwitches()` (Predict Empty off generates instead of predicting; Ray Demand off
  ranks the first-unknown subchunk below DEMAND; Edge Pre-save off makes 0 background edge saves, on makes 1) and
  the 20-slot path with each switch off; `PASS (0 failed checks)`.
- `chunk_inspector_test.js`: the buttons show the engine bits, flip one bit each, follow a change made elsewhere,
  and are disabled without the export.
- `tests/ui/run.sh`: menu goldens regenerated for the Engine page and the new Chunk Loading page.

## Cost
+1 B DRAM (`res_features`); the new menu names and descriptions are flash strings. Not compiled for the ESP8266 in
this round. Not run on the board.
