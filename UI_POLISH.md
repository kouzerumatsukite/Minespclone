V59 final UI polish (based on the tagged-release ZIP)
- Output menu hides renderer-specific options and HDDA-only coarse occupancy previews on other renderers. Unsupported saved/selected output falls back to Normal (ID 0).
- Rename Texture to Normal; remove Spawn camera subtitle.
- Retune leaf-only RGB palette entries 15–17 to (27,88,35), (43,126,46), (63,151,58). Material IDs and generation unchanged.
- Desktop viewport card uses bounded top/bottom sticky positioning when it fits the browser height; normal layout on touch, narrow screens, solo view, or oversized cards.
- Rebuilt engine.wasm. Firmware source palette also changed, requires recompilation to apply to LCD.
- Tests passed: playground_test.js, native_diagnostic_test.js, test.js. Browser layout and physical ESP not tested.
- Native Y-Sweep ray slice tracing and Mixed Fast transport are not included in this patch.
