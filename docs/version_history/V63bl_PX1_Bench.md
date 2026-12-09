# V63bl — PX1 timing reference against one engine frame
**Timestamp:** 2026-12-09 10:20 WITA (UTC+08:00)
New `tools/px1_bench.sh [log files...]` (host, -O2) times `engineRenderViewport` (default renderer and OLED output, interlace off and on) and the PX1 log encoder/decoder on the same machine, and prints the encode/decode cost in frames, so it can be scaled by the device's own [RENDER-SPLIT] render time. Host result on the 19 captures (2,855,076 B): frame 0.95-0.97 ms with interlace (1.86-1.99 ms without); encode 5.5 us per 256 B block = 22 us/KB = 0.023 frames per KB; decode 22-28 us/KB = 0.022-0.029 frames per KB. Scaled by a ~50 ms interlaced render on the ESP8266: about 0.3 ms per 256 B block, about 1.2 ms per KB of log text, and about 1.1-1.5 ms per KB when the viewer decodes. Rough: the renderer and the codec do different kinds of work, so treat this as an estimate until the device prints [LOG-TIME]. Tool-only change; firmware the same as V63bk apart from the version string. Version V63bl.
Validation: tool built and run twice on the host (numbers above); firmware compile and hardware not run.

Files: tools/px1_bench.cpp (new), tools/px1_bench.sh (new), firmware_version.h.
