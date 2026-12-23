# V64ek — USB serial input works again when no OLED sits on the I2S pins

**Timestamp:** 2026-12-24 03:45 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

`pinMode(3, ...)` in the I2S probe switches GPIO3 from U0RXD to GPIO (Arduino core and the nosdk8266 / nonos8266 shims
alike). Nothing switched it back when the OLED answered on other pins or was absent, so the UART RX FIFO never saw a byte.
`displayRestoreSerialRx()` writes IO_MUX GPIO3 (0x60000814) = 0 (function 0, U0RXD) at the end of `displayDetect()`.
Not hardware-validated: the host/emulator UART input does not model the pin mux. Level 5 (firmware compiles) only for nosdk8266.
