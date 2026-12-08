# V63az — interlace is available on the OLED again
**Timestamp:** 2026-12-08 23:15 WITA (UTC+08:00)
`loadConfig` forced `cfg.interlaced_lcd = false` on every boot in OLED-only builds, so the Display > Interlace toggle was overwritten at each start. The override is removed: the toggle now persists. V-Sweep traces every second column per frame (phase alternates, the canvas keeps the other columns), which should roughly halve the ~50 ms trace. A config saved by earlier OLED builds holds OFF; switch Display > Interlace to ON once. Includes V63ay.
Validation: source; host `tools/oled_gameplay_check.sh` new check: two interlaced frames (phase 0 then 1) of a static view equal one full frame for V-Sweep in all output modes, and for HDDA/plane sweeps in all modes except Vox Edges (HDDA) and FS Dither, which depend on neighbouring rows and are inherently different when rows are skipped; UI goldens pass; firmware compile and hardware not run. Gain and moving-camera look unmeasured.

