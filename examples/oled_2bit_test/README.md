# OLED 2-bit test (experimental)

Scene: four background shades (levels 0-3, 32 px each), a white and a black 2 px vertical line moving 1 px per frame in opposite directions.

Planes: H = bit 1 at `CONTRAST_HI`, L = bit 0 at `CONTRAST_LO` (about half). Brightness 0 : 1 : 2 : 3.

Try in this order:
1. `PLAYER 0` (GPIO bit-bang) — should work on any ESP8266 and tells you whether the scene and gray levels look right. Serial prints the time per frame.
2. `PLAYER 1` (SPI dual, blocking) — needs a logic analyser or scope first: check SCL frequency (= `SPI_PHASE_HZ / 3`) and that SDA/SCL are not swapped (`OLED_PHASE_SDA_BIT`).
3. `PLAYER 2` (SPI dual, asynchronous): the plane is turned into 63-byte chunks (a data byte = 7 stream bytes from a 48 B table) and a Timer1 ISR every `CHUNK_US` (30 us) refills the FIFO and restarts the shift, while `loop()` renders the next frame into the second plane set. Needs `PLAYER 1` to work first. Lines are assumed to hold their level between chunks. About 3.5 ms of flush per plane, with roughly 85 % of the CPU free during it (estimate, not measured).
4. `USE_MUX_SYNC 0/1` — film in slow motion; with 0 a brightness band across the screen means the contrast switch lands mid-scan, with 1 the band should disappear if `0xA8` restarts the scan.

Host test: `g++ -std=gnu++17 -I examples/oled_2bit_test tests/cpp/oled_phase_test.cpp -o /tmp/t && /tmp/t`

## Serial console (115200 baud)
Type hex bytes and press Enter: they are sent to the SSD1306 as one command transaction, e.g. `D5 F0` (display clock / prescaler), `D9 22` (pre-charge), `DB 20` (VCOMH), `A8 3F` (mux).
Settings persist until `:i` re-runs the init. Sketch commands: `:p` pause animation, `:i` init, `:h xx` / `:l xx` contrast of high / low plane, `:s 0|1` mux sync.
Contrast (`81`) and mux (`A8`) are re-sent before every plane, so change them with `:h`, `:l` and `:s`.
