# V62s — Heap-Allocate Optional OLED Menu Framebuffer

- Replace the unconditional 1,024-byte static `oled_menu_framebuffer` with a nullable pointer and lazy heap allocation.
- Allocate and zero the portable framebuffer only when the OLED preview renderer first runs. Builds with the OLED menu and preview disabled now retain only the small canvas object and null pointer in static storage; they do not reserve the 1 KiB framebuffer.
- Keep physical SSD1306 builds bound directly to LovyanGFX's panel framebuffer; do not add a second framebuffer allocation.
- If the preview framebuffer allocation fails, report the failure and fall back to the TFT menu where available.
- The preview framebuffer remains allocated for the lifetime of the application after first use; no repeated allocation/free churn is introduced.

## Validation scope

- Source checks verify the 1,024-byte global array is removed, the allocation is exactly `OLED_MENU_FB_SIZE`, the buffer is zero-initialized before binding, and the physical OLED path does not allocate a duplicate buffer.
- No Xtensa cross-build or physical ESP8266 validation is claimed. Runtime heap availability and LovyanGFX's own panel-buffer allocation remain separate measurements.
