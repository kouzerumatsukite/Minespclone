# V62s — OLED Heap Framebuffer

The portable OLED preview canvas no longer reserves 1,024 bytes of static DRAM. Its framebuffer is allocated lazily with `malloc(OLED_MENU_FB_SIZE)` on the first preview render and bound to `OledMenuCanvas`. The allocation is zeroed before use and retained for the application lifetime.

The physical SSD1306 path continues to draw through LovyanGFX's panel buffer and does not allocate this portable framebuffer. If the preview allocation fails, the UI logs the failure and falls back to the TFT menu where that display is available.
