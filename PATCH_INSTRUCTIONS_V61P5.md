# V61p.5 patch instructions

1. Back up the V61p.4 project and saved worlds.
2. Extract this patch ZIP over the project root, preserving directory paths.
3. Build and flash the ESP8266 firmware.
4. Verify TFT menu scrolling in both directions, then verify OLED scrolling if enabled. The OLED 128×64 layout is intentionally unchanged.
5. Change Slab Pool in Engine Settings. Confirm the console reports the requested cap and estimated memory, and says it takes effect on next world initialization. Start/continue a world and confirm the actual `[Pool]` allocation report.
6. Observe that network status and console output update without a full TFT menu clear. Check Wi-Fi reconnect transitions.
7. Exercise world metadata save and reload. The atomic temporary/backup/rollback sequence is unchanged; cooperative yields occur only at safe transaction boundaries.

The patch retains the V61p.4 byte-wise font-offset fix, V61p.3 table alignment, and V61p.2 TFT pixel transaction fix. Native tests pass, but they do not substitute for ESP8266 target compilation or hardware validation.
