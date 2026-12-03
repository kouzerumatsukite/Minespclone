# V61p.1 Compile-Fix Patch Instructions

Base: **Minespclone V61p — shared font renderer and live diagnostics**

## Apply

1. Back up your current V61p project.
2. Extract this patch archive over the V61p project root, preserving folder paths.
3. No files need to be deleted.
4. Compile the firmware again with your existing board settings and libraries.

## Files changed

- `firmware/minespclone/fonts.h`
- `firmware/minespclone/device_oled_menu.h`
- `tests/cpp/font_adapter_test.cpp`
- `tests/results/V61P_COMPILE_FIX_TEST_RESULTS.txt`
- `docs/CHANGELOG.md`
- `docs/version_history/V61P_COMPILE_FIX.md`

This is a narrow compile correction. It preserves V61p display behavior and all hardware defaults, including ST7735 CS=4, DC=5, and the SSD1306 feature defaults.

ESP8266/ESP32 Arduino target compilation and physical hardware testing are not claimed as completed; please verify with your installed board core and LovyanGFX version.
