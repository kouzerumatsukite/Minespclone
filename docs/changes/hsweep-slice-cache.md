---
title: Cache H-Sweep Y slices and batch empty-square crossings
summary: Reuse eight exact scanline-local occupancy slices and batch ordered XZ jumps, reducing ESP8266 emulated H-Sweep frame time without extra heap or pool storage.
---
H-Sweep now caches exact 8×8 Y-slice occupancy, gathers aligned word bits for packed/extended chunks and uses the binary/inline accessors. The scanner replaces repeated ring/summary probes with cached directional masks, fast bounded event arithmetic and exact empty-square exits. Unknown policies, event budget, glass, textures and storage stay exact. Render Lab shows actual slice cache fills/hits and empty reuse. Other renderer IDs and defaults remain unchanged.

[Detailed results and raw benchmark CSVs](../HSWEEP_OPTIMIZATION.md). Native 576-frame sweep matches hashes, true hits and ray events. Narrow/wide sanitized exact frame and arithmetic checks and real WASM diagnostics pass. Actual NoSDK frozen Riverlands: H-Sweep 4.20→5.70 FPS in a two-mode comparison, 4.30→5.40 in the full five-mode comparison (other four modes within 0.3% frame time); opt-in binary+inline 3.00→4.50 FPS. IRAM +384 B, DRAM unchanged, H-Sweep compiler frame +112 B plus 48 B tile builder. No new heap/pool bytes; device hardware and runtime stack watermark pending.
