# V63ao — OLED one-line description and HUD
**2026-12-08 16:23 WITA**

- `renderOledMenu`: description marquee at y=48, HUD at y=56, both drawn on every page.
- `renderOledMenuScreen`: description is the whole plain text (no split); HUD = STA/AP slide only.
- `oledMenuAnimationTick`: the 4 s slide runs on every page.
- Log viewers: alert inversion removed; `menuLogScrollClamp`; Up/Down 1 line, Left/Right one page.
