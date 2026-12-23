---
title: Grey OLED over I2S (I2S and I2S async transports)
summary: New OLED Grey Tuning transports I2S and I2S async for the SSD1306 grey modes on ESP8266 (OLED SDA on GPIO3 = I2S DOUT, SCL on GPIO2 = I2S WS). Host-tested and compiled on Arduino core 3.1.2; not run on hardware.
---
The I2S transmitter of the ESP8266 now drives the SSD1306 like the dual-SPI trick does, with a different wiring:

| OLED | ESP8266 |
|---|---|
| SCL | GPIO2 (D4), I2S WS |
| SDA | GPIO3 (RX), I2S DOUT |

GPIO3 is the serial RX pin, so serial input (the web remote over USB serial) does not work with this wiring.

**How it works.** WS toggles every 16 bit clocks, so it is a 50 % duty SCL that never idles high; DOUT carries SDA. Every I2C bit is one 32-bit word (one WS period) and SDA changes in the middle of each half, 8 bit-clock slots away from both SCL edges. The SSD1306 ignores SCL clocks until it sees a START, so between transactions the bus just keeps clocking with SDA high. `oled_2bit_i2s.h` transcodes the existing phase stream (the one the SPI transports send) into these words, so plane time, Park / Park+write, page order, HUD skipping and double buffering are the same code as for SPI. A STOP followed by a START inside one high phase becomes two frames (plus idle frames when the bus-free time needs them).

**Transports.** `I2S` (blocking, the DMA keeps running between sends and clocks idle frames) and `I2S async` (the refill interrupt keeps cycling the planes). The Transport row cycles I2C, I2S, I2S async on I2S wiring, I2C, SPI, SPI async on the SPI header wiring; a saved SPI setting becomes the matching I2S one on I2S wiring and back. The speed is the existing "I2C speed" row: SCL = 5 MHz / (div1 x div2) (400 kHz needs 12; the dividers are limited to BCK <= 40 MHz). Above about 600 kHz the refill interrupt may not keep up.

**DMA.** Six buffers of 64 words (1.5 KB) in the SLC ring, refilled right after each one is sent from the SLC interrupt, so a refill plays five buffers later. Holds (plane time, mux park) are timed against when each word reaches the pins, not against the refill.

**Pins and data order.** At session start the firmware sends three one-bit words at SCL 2 kHz and samples WS and SDA on GPIO_IN to find where each data bit lands against WS (the I2S format delays data by a bit clock and the core's channel order is unclear). It logs `[OLED2] I2S slots: ...` and builds the word layout from it; if the pins show nothing it logs `I2S probe inconclusive` and uses the core's documented order. Data edges sit in the middle of each half, so one slot of error does not matter.

**Wiring detection.** `displayDetect()` probes GPIO3/GPIO2 after the dual pair and before the CS/DC pair (`WIRING_I2S_HEADER`); the OLED then runs OLED-only like the SPI header wiring. On a board with nothing on those pins the probe is one more failed address on RX/D4 at boot.

**IRAM.** IRAM was down to 673 B free. The I2S refill code takes about 1.2 KB, so `PlaneStream::next` no longer contains the one-transaction (non-paged) path on the device (`OLED2_PAGED_ONLY`; the firmware has always streamed page by page, host tests still use the old path). Net: IRAM 32,687 of 32,768 B, 81 B free. Any further IRAM_ATTR code needs room found elsewhere first.

Arduino ESP8266 (reference) and the bare-metal `nonos8266` / `nosdk8266` targets. The bare-metal builds use the same driver block; `firmware/minespclone/esp8266_slc_i2s_regs.h` supplies the SLC / I2S registers (offsets as in the Arduino core and cnlohr/nosdk8266 `dmastuff.h`), the SLC interrupt (INUM 1) through the ROM `ets_isr_attach/unmask`, the audio clock enable through ROM `rom_i2c_writeReg_Mask`, and GPIO2/3 function 1 through `nosdk_pin_function()`.

## Validation
- source written: yes
- host tests: `tests/cpp/oled2_i2s_test.cpp` (real PlaneStream output with 1..3 planes, both line orders, three slot maps and 0/1 idle frames, decoded from the I2S words by a model I2C slave: same transactions as the phase stream, ACK low, SDA changes only in the middle of a half; STOP+START frames; calibration analysis; dividers; Transport row cycling); `tests/cpp/display_detect_test.cpp` gains the I2S wiring. `tests/ui/run.sh` passes.
- firmware compile: Arduino ESP8266 core 3.1.2, d1_mini 160 MHz, links; IRAM 32,715 B (53 B free), DRAM +0.2 KB static.
- firmware compile, nonos8266 (SDK 2.2.x, 160 MHz): links, IRAM 28,988 B. nosdk8266 (Debian `gcc-xtensa-lx106` + picolibc, 160 MHz): links, IRAM 5,184 B, `i2sIsr` / `i2sFill` land in IRAM.
- emulator (esp-emu-gui, nonos8266 160 MHz image, SSD1306 on GPIO3/GPIO2, `--i2s-out`): the I2S wiring is detected; switching the demo HUD to I2S / I2S async starts the SLC DMA ring (about 385 kHz SCL, 49.5 planes/s at 10 ms plane time); decoding the 3.7 M captured words with a model I2C slave gives address 0x78, the setup commands, page addressing, 128-byte data pages and contrast 255 / 128 per plane, SDA edges only at slot 8 of each half. The emulator does not drive WS / DOUT onto the GPIO pins, so its SSD1306 stays blank and the slot probe reports "inconclusive" (default bit order is used). Its SLC model clears a descriptor's owner bit when a buffer ends, so the refill interrupt sets `owner = 1` again (harmless on silicon).
- hardware: not run. Needs: OLED SDA to GPIO3, SCL to GPIO2; check `[OLED2] I2S slots` / `I2S SCL` in the log, then I2S and I2S async at 400 kHz, then faster; watch the status line planes/s.
