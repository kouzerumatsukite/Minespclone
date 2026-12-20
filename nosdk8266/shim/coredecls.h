#pragma once
// V64ap: platformYield() -> esp_yield() moves buffered UART TX bytes into the FIFO (nosdk8266 and nonos8266).
extern "C" void nosdk_uart_pump(void);
static inline void esp_yield() { nosdk_uart_pump(); }
