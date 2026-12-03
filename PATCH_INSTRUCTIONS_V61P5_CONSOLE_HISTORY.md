# V61p.5 console-history follow-up patch

Base: V61p.5 menu-hover + Wi-Fi lifecycle build.

1. Extract this archive into the project root, preserving directory paths.
2. Replace `firmware/minespclone/device_ui.h` and `firmware/minespclone/menu_console.h`.
3. Replace `tests/cpp/menu_console_test.cpp`.
4. Merge/replace `docs/CHANGELOG.md` and add `docs/version_history/V61P5_CONSOLE_HISTORY.md`.
5. Rebuild the ESP8266 firmware and verify the TFT menu on hardware.

Behavior:
- Retain eight console rows in a circular history buffer; the footer still shows exactly two live rows.
- Entries with descriptions continue to show their four-line descriptions.
- Entries whose four description strings are all null/empty show four rows of console history instead.
- The newest four retained lines are shown by default, newest at the bottom.
- On a history-viewer entry, left/A browses older output and right/D returns toward newer output. Menu selection is unchanged.
- The two pinned STA/AP rows remain fixed and are not part of the scrolling history.
- Existing 24-column word-aware wrapping and ANSI color handling are preserved.

Validation: all eight native C++ test programs compile and pass. This does not constitute an ESP8266 target build or physical display test.
