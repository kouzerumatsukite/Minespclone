---
title: USB serial input works again when no OLED sits on the I2S pins
summary: displayDetect() probes the I2S wiring on GPIO3 (the serial RX pin) and left the pad on GPIO, so keys sent over USB serial (w/s/a/d, Enter, $K: packets) were ignored while serial output still worked. GPIO3 now goes back to U0RXD after the probes unless the OLED is found there.
---
`pinMode(3, ...)` in the I2S probe switches GPIO3 from U0RXD to GPIO (Arduino core and the nosdk8266 / nonos8266 shims
alike). Nothing switched it back when the OLED answered on other pins or was absent, so the UART RX FIFO never saw a byte.
`displayRestoreSerialRx()` writes IO_MUX GPIO3 (0x60000814) = 0 (function 0, U0RXD) at the end of `displayDetect()`.
Not hardware-validated: the host/emulator UART input does not model the pin mux. Level 5 (firmware compiles) only for nosdk8266.
