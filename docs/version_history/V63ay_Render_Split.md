# V63ay — `[RENDER-SPLIT]`: where the frame time goes
**Timestamp:** 2026-12-08 22:55 WITA (UTC+08:00)
V63ax capture: HUD 87 -> 0.3-0.9 ms, render median 75 ms, flush 22.4 ms, but `[FPS]` frame time (~135 ms median) is well above render+HUD+flush. New line after each `[OLED-TIME]`: `[RENDER-SPLIT] trace | shade | dither | sky | yield ms/frame | other(loop outside render) ms/frame`. shade/sky/yield/dither are measured with the CPU cycle counter inside V-Sweep (`RPROF_*` macros in renderer.h, OLED-only builds; about 1 ms/frame overhead), trace = render minus those four, "other" = gap between frame starts minus time spent in the previous `renderOledWorld` (input, physics, streaming, WiFi). Other renderers report dither only. Includes V63ax.
Validation: source; host `tools/oled_gameplay_check.sh` and UI goldens pass (print path compiled, host Serial mock discards output); firmware compile and hardware not run. Instrumentation cost on hardware unmeasured.

