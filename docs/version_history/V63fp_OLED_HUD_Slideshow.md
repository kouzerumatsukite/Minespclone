# V63fp — OLED menu HUD: 4-slide status slideshow with heap
**Timestamp:** 2026-12-12 06:30 WITA (UTC+08:00)
Owner's request: see the free heap on the OLED; slideshow of STA, AP, URL and clients + heap.
- `device_ui_oled.h`: the bottom HUD line now cycles every 4 s through 4 slides: `STA READY: <ip>`, `AP READY: <ip>`, `http://minespclone.local`, `Client: N  Heap free: NKB` (falls back to `Cli: N  Heap: NKB` if wider than 124 px). STA/AP slides keep their DISABLED / CONNECTING / WAITING / INACTIVE texts.
- Slide index = (index + elapsed steps) mod 4 (was a 2-way toggle).
- Validation: source, host tests (`tests/ui/run.sh`) `tests/ui/run.sh` rc=0 (OLED golden hash updated for the added colon); firmware compile and hardware run: not done.
