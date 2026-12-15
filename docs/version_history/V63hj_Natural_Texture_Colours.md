# V63hj — Natural texture colours

**Timestamp:** 2026-12-15 21:20 WITA (UTC+08:00)

## Why

The owner found the normal textured view's colours weird and asked for more natural ones. The old palette used bright, saturated tones (grass #22c55e, sand #fde047, water #0ea5e9, planks orange).

## Change

`firmware/minespclone/renderer.h` `base_rgb` (shared by the firmware and the render lab engine):

| Index | Role | Before | After |
|---|---|---|---|
| 0–2 | bedrock (2 also stone dark, cobblestone mortar) | slate blues | neutral greys 40 / 62 / 96 |
| 3 | stone | 148,163,184 | 126,126,126 |
| 4–5 | dirt | 101,53,15 / 138,76,24 | 106,76,50 / 132,95,63 |
| 6–8 | grass | 22,163,74 / 34,197,94 / 74,222,128 | 74,118,44 / 94,144,54 / 116,164,68 |
| 9–10 | sand | 234,179,8 / 253,224,71 | 204,188,140 / 222,207,158 |
| 11–12 | water | 14,165,233 / 56,189,248 | 50,96,168 / 70,120,194 |
| 13–14 | bark (13 also wood rings, plank seams) | 120,53,15 / 161,82,26 | 80,58,35 / 108,82,52 |
| 15–17 | leaves | 27,88,35 / 43,126,46 / 63,151,58 | 42,88,34 / 58,110,44 / 78,130,54 |
| 18–19 | cobblestone | 148,163,184 / 203,213,225 | 116,116,114 / 140,140,136 |
| 20–21 | wood top, planks | 180,83,9 / 245,158,11 | 172,138,88 / 190,156,104 |
| 22–23 | cloud (22 also snow speckle) | 226,232,240 / 248,250,252 | 222,228,234 / 242,245,249 |
| 24–26 | sky / ice, snow | unchanged | unchanged |
| 27–31 | not used by textures | unchanged | unchanged |

The texture atlases, the face shade factors and the diagnostic palette (V63hi) are unchanged.

## Validation

- `bash tests/ui/run.sh`: passes.
- Before / after frames of presets 0, 4 and 8 and the 13 block textures compared by eye (render lab engine in Node).
- Not run in a real browser or on the device.
