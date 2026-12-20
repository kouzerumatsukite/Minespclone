# V64ah — Grey OLED over I2S — frames span two words, probe empties the FIFO

**Timestamp:** 2026-12-20 06:24 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

On a real board (logic capture from the owner, 2026-12-20) and in espemu (hwtest11 I2S model) the grey modes over I2S froze the OLED. Both showed the same two faults.

**Word order.** With the core's I2SC settings (RIGHT_FIRST, MSB_RIGHT, TRANS_MSB_SHIFT) a 32-bit word goes out as bits 31..16 while WS is high, then bits 15..0 while WS is low, most significant bit first, the data one slot behind WS. The transcoder built each frame (SCL low half, then SCL high half) into one word, low half in bits 15..0 and high half in bits 31..16, so every high half went out one SCL period late. SDA then changed right at the SCL edges (slots 1 and 17 after WS rises in espemu, at the edges in the capture) and the panel saw START/STOP noise: in espemu the decoded address was 0x00 instead of 0x78. Now `Transcoder::put()` pairs the previous frame's high half with this frame's low half (`Words::word(prevHc, lc)`); the pending high half goes out with the next word or the next idle word, so no edge is lost when the stream pauses.

**Probe.** `i2sProbeBit()` sends one word (bit 0, 1, then 16) at 2 kHz and samples the pins. The TX FIFO still held the previous words, so at 2 kHz the pins showed the first probe's word for all three and the probe was always inconclusive (bit0 16, bit1 16, bit16 16, the same on the board and in espemu). The FIFO is now reset before each probe and after the last one. The probe result no longer rebuilds the slot map (a rebuilt map cannot say that a frame spans two words); `probeLag()` checks it against the expected layout and logs `[OLED2] I2S slots: bit0 16, bit1 15, bit16 0 (expected layout, data lag 1 slot)` or a warning. `mapFromProbe()` is gone.

## Validation
- host tests: `tests/cpp/oled2_i2s_test.cpp` now plays the words out in pin order (high half-word first, WS leading by 0 or 1 slot) and decodes them with the model I2C slave: all pass; the old pairing fails it (49 checks). `probeLag` checked on synthesized probe captures. `bash tests/ui/run.sh` rc 0.
- firmware compile: nosdk8266 IRAM 5,292 B (+16), nonos8266 IRAM 29,068 B (+20), Arduino ESP8266 core 3.1.2 IRAM 32,739 of 32,768 B (+20, 29 B free).
- espemu (Kouzerumatsukite/espemu 14660d4, OLED on GPIO3/GPIO2, Grey Settings Transport I2S, Grey Gameplay on), nosdk8266 and Arduino builds: the probe logs bit0 16, bit1 15, bit16 0; decoding the GPIO2/GPIO3 waveform gives only transactions to 0x78, SDA changes only at slots 9 and 25 (mid-half + 1 slot lag), and replaying them into an SSD1306 model shows the grey game picture with its HUD. espemu's own OLED view stays on the last menu frame because its SSD1306 decoder only reads pins driven as GPIO, not by I2S.
- hardware: not run yet. On the board try I2S at 400 kHz first (the capture ran at 1 MHz, above the ~600 kHz the refill is rated for).
