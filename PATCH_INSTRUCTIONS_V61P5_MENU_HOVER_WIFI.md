# V61p.5 menu hints + Wi-Fi lifecycle patch

Apply this patch over the V61p.5 save-codec-yield build (including the sticky-status one-pixel correction).

1. Extract the patch archive into the project root, preserving directories and allowing the listed files to be replaced.
2. Replace `firmware/minespclone/device_ui.h`, `firmware/minespclone/server.h`, and `firmware/minespclone/menu_console.h`.
3. Replace `tests/cpp/menu_console_test.cpp` so the word-wrap regression cases are included.
4. Merge/replace `docs/CHANGELOG.md` and add the new version-history document.
5. Rebuild the ESP8266 firmware and test the menu plus STA connection transitions on hardware.

Behavior:
- Moving the highlight onto notable menu entries emits one context hint, without per-frame log spam.
- Save Slot / Continue World reports whether LittleFS is available and whether selected-slot metadata exists.
- New World warns if the selected slot already has metadata.
- Slab Pool and Region Cache show their configured memory context.
- Wi-Fi logs connecting, connected/IP, disconnected/reconnecting, timeout, and AP fallback transitions.
- Disconnect transitions now mark the menu status for refresh.

No credentials are printed. The two-line rolling console and OLED geometry are unchanged.

Validation performed: native `menu_console_test` and source-level transition/hint checks. ESP8266 target compilation and physical hardware testing were not available in this environment.
