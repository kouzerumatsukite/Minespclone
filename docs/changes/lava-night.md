---
title: Lava terrain and selectable night rendering
summary: Reuse voxel ID 11 as lava, add deterministic underground chambers via generator V10, and choose Day/Night without extra per-voxel lighting memory.
---
2026-12-23 10:57 WITA (UTC+08:00).

- Voxel ID 11 (0xB) is now Lava, with two orange/amber texture colors using the existing 32-entry palette and consistent Map, Chunk Inspector, preview and diagnostic colors. Previously placed cloud voxels become lava; the separately rendered sky clouds remain unchanged. No change to the 4-bit voxel encoding, R55 records or allocation unit sizes. Lava is an opaque, solid block for now; flow, damage and local light propagation are not implemented.
- New terrain generator V10 defaults in the device New World menu at every height and is selectable in Map and Render Lab (new seed/height selects V10). It retains height scaling from V9, adds rare underground stone-contained lava pools at Y=2–5 with two open blocks above, and never replaces bedrock or water. No pools in Superflat. Existing generator versions 0–9 remain deterministic, with 50,400 sampled legacy subchunks matching the earlier baseline (FNV hash 9b7e9325). No new persistent terrain RAM.
- Display > Sky Time on device and Day/Night in Render Lab select global visual ambient lighting. Night uses a navy sky, dimmer Fast/Fancy sky clouds, dark fog and half-intensity textured terrain; lava stays bright. Day remains the default; the setting persists in device configuration and browser preferences. No automatic cycle or per-voxel light storage.
- Native lava material save/Continue and renderer tests, V10 geometry and legacy-generation tests (ASan/UBSan), actual WebAssembly maps/scenes and all five renderers with three cloud modes pass. ESP8266 NoSDK 160 MHz links at 28,788/32,768 B IRAM and 12,776 B static DRAM. Physical board performance remains unmeasured.
- Desktop storage opens now explicitly use binary mode. Windows CRT text mode had translated V10's metadata generator byte (0x0A) to CRLF and could truncate data at 0x1A. Native smoke explicitly verifies write, append, seek/update and byte-for-byte readback of those values before its R55 save/Continue check.
