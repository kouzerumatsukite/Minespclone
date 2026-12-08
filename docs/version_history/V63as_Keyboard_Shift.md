# V63as — keyboard shift
**2026-12-08 18:30 WITA**

- Fix: letters on keyboard rows 1-2 ignored shift (OLED and TFT share `wifiManagerKeyboardAction`).
- Shift: once = one-shot, twice = lock, third = off; on 123 the key opens SYM (one symbol), twice = SYM locked.
- OLED: shift icon on 123/SYM (was text `sym`/`123`), lock bar, title `CAPS`; TFT: `CAP` label.
