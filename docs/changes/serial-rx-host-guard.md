---
title: GPIO3 serial-RX restore only on real Xtensa hardware
summary: displayRestoreSerialRx() wrote IO_MUX 0x60000814 in the desktop, WASM and host-test builds too, because the desktop shim defines ESP8266 and ARDUINO_ARCH_ESP8266. It is now guarded with __XTENSA__; the board builds (Arduino, nosdk8266, nonos8266) are unchanged.
---
PR 186 fixed USB serial input on the board but its raw register write ran on the host and crashed the simulator and host tests.
