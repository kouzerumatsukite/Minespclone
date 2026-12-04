# V62i Cooperative Render Boundaries

V62i addresses two independently observed problems in the V62h capture:

1. Repeated `Panic core_esp8266_main.cpp:191 __yield` events occur immediately after `MENU_RENDER` completes, with the last RTC stage `LOOP_MENU_YIELD`. The main-loop yield sites now use the existing `platformYield()` adapter, which uses `esp_yield()` on ESP8266.
2. Renderer paths held a LovyanGFX write transaction across CPU-heavy traversal and called `platformYield()` before closing it. Pixel transfers are now wrapped in short transactions, and traversal loops receive bounded cooperative checkpoints outside those transactions.

Additional RTC stages identify the active renderer branch and whether a scheduler call or render completed.

This is a diagnostic and scheduling change, not a claim that the remaining LittleFS/compaction hardware-watchdog path is fixed.
