# V62w — Log Settings and Persistent Session Logs

- Replaced the main-menu `Show Log` entry with `Log Settings`.
- Added `Show Session Log`, retaining the existing live rolling console viewer.
- Added persistent `Record Logs` ON/OFF toggle stored in `/logs/record.cfg` (default OFF).
- When enabled, each boot starts a distinct `/logs/session_XXXXXX.txt` file.
- Added `See Logs` browser, showing up to seven newest session files.
- Added a bounded-memory saved-log viewer that reads directly from LittleFS and wraps rows without loading the entire file into RAM.
- Added a confirmation page before `Wipe Logs`; only session log files are removed. The recording preference is preserved, and a fresh session file is created if recording remains enabled. Added Back navigation to the main menu.
- Serial output and the live RAM console continue independently of file recording. Only messages sent through `platformLog()` are persisted; direct Serial diagnostics remain Serial-only.
- No EngineConfig EEPROM layout changes.
- TFT supports live and saved log viewers. OLED-only builds retain the menu entries but display a notice that full-screen log viewing requires TFT.
- Hardware validation: not yet performed.
