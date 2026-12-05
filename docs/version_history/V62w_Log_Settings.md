# V62w Log Settings

## Menu structure

Main Menu → Log Settings

1. Show Session Log — opens the existing live RAM console viewer.
2. Record Logs — persistent ON/OFF toggle.
3. See Logs — lists up to seven newest saved session files.
4. Wipe Logs — opens a confirmation page before deleting saved session files.
5. Back — returns to the main menu.

## Storage

- Directory: `/logs`
- Persistent recording setting: `/logs/record.cfg` (one byte, 0=OFF, 1=ON; default OFF)
- Session files: `/logs/session_XXXXXX.txt`
- Each boot creates a new session file when recording is enabled.
- The recording preference is not stored in `EngineConfig`; existing EEPROM layout remains unchanged.

## Behavior

- Serial and live RAM logging are unchanged. Only formatted `platformLog()` messages are persisted; direct Serial diagnostics are not copied to the file.
- File recording is opt-in and independent from the live console.
- File writes append the formatted message and flush after each `platformLog` call. Recording starts after LittleFS mounts, so messages emitted before filesystem initialization are not included.
- Saved log viewing reads from LittleFS in bounded fixed-width rows; it does not allocate a whole-file buffer.
- Wipe removes only `session_*.txt`; it leaves `record.cfg` intact. If recording is enabled, a new session file is opened after wiping.
- The file browser displays at most seven newest sessions to fit the current menu model.

## Platform note

The saved-file browser/viewer is implemented for TFT. SSD1306-only builds show a notice for full-screen live/saved log viewing, matching the existing live viewer limitation.

## Validation status

Source-level review only. Compile and hardware testing are still required, especially LittleFS directory enumeration, file append/flush behavior, and saved-log scrolling on ESP8266.
