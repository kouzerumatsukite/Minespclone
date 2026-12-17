---
title: Arduino-ESP32 core 2.x envs build with C++17
summary: esp32_core2_* envs now pass -std=gnu++17 (core 2.x defaults to gnu++11), fixing the first Pages build of V64l, which failed in the core 2.x job and so skipped the whole Pages deploy.
---
The first Pages run after V64l (run 50086693019) failed in `Build arduino_esp32 core 2.x`:
`device_ui_tft.h:472`, `device_ui.h:1723` (`deviceUiKeyboard::State`), `device_ui_oled.h:142`
(`KeyboardView`) and `:486` (`HudView`) brace-initialise structs that have default member
initialisers. That is valid from C++14 on, but Arduino-ESP32 2.0.17 (GCC 8.4) compiles with
`-std=gnu++11`. Because `deploy` needs every build job, the whole Pages deploy was skipped. The other
jobs, including nosdk32, passed.

`[esp32_core2_base]` now has `build_unflags = -std=gnu++11` and `build_flags = -std=gnu++17`.

## Validation
- Same error reproduced on host g++ with `-std=gnu++11` on a minimal struct, gone with `-std=gnu++17`.
- Core 2.x compile itself: not run here (PlatformIO registry blocked in the review container); it
  runs in the Pages workflow after merge.
- No hardware.
