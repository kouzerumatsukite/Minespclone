# V59 diagnostic RGB888 output

Apply after V59 final UI polish and Hierarchy RGB patches. Replace JS and WASM together. Normal remains RGB565 and uses the existing renderer and framebuffer. Diagnostics return packed opaque RGBA8888 words (`0xFFBBGGRR`, little-endian WASM memory), consumed directly by Canvas ImageData. Metric counters remain uint16. The diagnostic framebuffer is 57,344 bytes (56 KiB), 28 KiB larger than before, browser-only.

Diagnostic flat textures and sky use the original full-precision shared palette; diagnostic shading, eight-level distance fog, heatmaps, and the hierarchy composite no longer quantize through RGB565. The shared base palette is now accessible to the WASM adapter; normal palette generation is unchanged. Native sky misses identify the two existing sky colors from the normal framebuffer; occupied pixels use native hit metadata. Crosshair stays opaque white. Renderer-specific output availability and HDDA reference trace semantics are unchanged.

Tests run: build.sh, hierarchy_rgb_test.js (86,016 exact composite pixels), native_diagnostic_test.js, test_adaptive_fog.js, test_hierarchy.js (172,032 metric comparisons), diagnostic_rgb888_test.js (516,096 identical normal pixels against previous WASM; 342 opaque diagnostic frames), playground_test.js (mock DOM). To reproduce the previous-WASM parity test, retain the engine.wasm from the hierarchy RGB patch before replacing it and pass its path to `node diagnostic_rgb888_test.js /path/to/old/engine.wasm`.

No actual browser visual or ESP hardware compilation test. No mixed-fast scene codec or native Y-sweep ray slice changes.
