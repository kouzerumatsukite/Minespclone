# V61p.5 follow-up — Show Log

Base: `Minespclone_V61p5_scrollable_console_history_full.zip`

## Install
1. Back up the current project.
2. Extract this patch over the existing project, preserving directory paths.
3. Rebuild firmware and upload to the ESP8266.

## Changes
- Adds `Show Log` as the fifth main-menu entry.
- Space/select enters and exits the dedicated full-screen TFT log view.
- Up/down arrow navigation scrolls older/newer log history.
- Hides menu selection and description while viewing logs.
- Moves pinned STA/AP status below the header and expands the log viewport below it.
- Retains 32 console lines; compact footer remains two rows and description-free menu history remains four rows.

## Validation
All native C++ tests under `tests/cpp/` passed with the host compiler. ESP8266 target compilation and physical TFT verification remain pending.
