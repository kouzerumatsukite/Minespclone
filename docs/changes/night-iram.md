---
title: Keep night shading within ESP8266 Arduino IRAM
summary: Precompute day/night palette on mode changes and keep the shared cloud fade lookup in flash on the tight Arduino ESP8266 target; preserve night rendering and lava brightness.
---
2026-12-23 11:44 WITA (UTC+08:00). V64dn's Pages build failed to link the Arduino ESP8266 .text1 section, while NoSDK, nonos and other firmware/WASM builds passed. Bake ambient brightness into the existing palette only when toggled, retaining the original hot-path palette lookups and exact V64dn colors. Keep one non-inlined cloud fade helper in flash only on tier-1 ESP8266; the other targets retain their inline lookup. No extra static palette or per-voxel RAM. The texture swatch API continues to return daytime colors regardless of sky mode. Native before/after comparison matched all 60 complete frames (5 renderers × 3 cloud modes × 2 fog modes × day/night).

Local PlatformIO reproduced the V64dn linker overflow at 160 MHz, then linked both Arduino ESP8266 160 and 80 MHz using core 3.1.2 / GCC 10.3.0 / LovyanGFX 1.3.1 / ESPAsyncTCP 2.0.0 / ESPAsyncWebServer 3.12.1. Both builds use 32,673/32,768 B of the IRAM segment (95 B free). The two network libraries were fetched from their matching GitHub tags as a workaround for a blocked registry mirror; repository dependency definitions were not changed. Physical-device FPS is not measured.
