# V61p.5 sticky-status pixel correction

Base: V61p.5 Directional Menu & Diagnostics

This follow-up moves both pinned network-status text rows up by exactly one pixel:
- STA row: y=96 -> y=95
- AP row: y=104 -> y=103

The status background, separator, console region, row spacing, OLED renderer, and all other UI geometry remain unchanged. This avoids the AP row touching/being overwritten at the boundary with the rolling console region.

## Apply
1. Back up your V61p.5 project.
2. Extract this patch over the project root, preserving directory paths.
3. Rebuild and flash the firmware.

This is a source-only coordinate adjustment; ESP8266 hardware validation is still required.
