# V64dm — Experimental 32, 64 and 128 block world heights

**Timestamp:** 2026-12-23 10:53 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Draft for #129, 2026-12-22 14:46 WITA (UTC+08:00). See [World height banks](WORLD_HEIGHT_BANKS.md) for implementation, exact RAM accounting, validation and limitations. Tall worlds have distinct save directories, metadata magic and banked R55 records. Continue validates the saved height before planning memory; old-world resizing is intentionally deferred. Keep tall worlds experimental until independent compatibility and physical-device review.

Current-main follow-up #159: bank-aware H-Sweep cache and all five renderers; independent full-pool host failures and actual ESP8266 NoSDK LittleFS warm/cold recovery with sampled heap and contiguous spans. See the updated report.

- Follow-up: [51/51 deterministic LittleFS power-cut cases](../TALL_POWER_CUT.md) on 64/128-height worlds after current V64dl integration; actual NoSDK espemu prefix injection, independent cold-reboot verification, explicit-air and acknowledged records preserved. Physical boards still untested. Full adaptive storage defaults retained.

- Height-aware generator V9 for new 64/128-block worlds; legacy V0–V8 remain unchanged. Map and Render Lab support all three heights, full-height slices and archives, and named scene round trips. See the height report.
