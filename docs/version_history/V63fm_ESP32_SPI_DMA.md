# V63fm — SPI grey transports on the ESP32 (Lolin32): VSPI dual output by DMA
**Timestamp:** 2026-12-12 00:06 WITA (UTC+08:00)
Owner's request: the dual-SPI trick on the classic ESP32 (Lolin32). The owner found the ESP32's I2C slower and unable to go higher.
- **Wiring:** the ESP32 "SPI header" wiring that displayDetect already knows (OLED only): SCK 18, MOSI 23 = SDA, MISO 19 = SCL. These are VSPI's IOMUX pins, so every 80 MHz / n clock of the SPI Clock row is available.
- **Transport:**
  - ESP-IDF `spi_master` on SPI3_HOST (VSPI), half-duplex, `SPI_TRANS_MODE_DIO`: both lines carry data, 2 bits per clock, the same pair layout as the ESP8266's dual write. The "SPI Lines" setting still swaps them if the ESP32 puts the bits the other way round.
  - The same phase stream (7-byte blocks, V63fb–V63fd framing). Chunks are up to 4,032 B (576 blocks, ~16k clocks) from two DMA buffers, two transactions in flight. So the only gaps are between DMA transactions, and each one ends at a block boundary, which keeps a gap harmless if the ESP32 releases MISO like the ESP8266 does.
  - **SPI async:** a FreeRTOS task on core 0 runs the stream. **SPI:** the same loop runs in the caller.
  - Holds (plane time, mux park, start line) are timed from when each chunk will reach the wire (cycle counts).
  - While a hold has nothing to send, the loop waits 20 µs at a time and blocks for a tick every 2 ms, so the idle task and the watchdog still run.
- **On close:** the VSPI device and bus are freed and LovyanGFX's I2C port 0 is released, so the panel init that follows takes 23/19 back for I2C.
- The log shows the clock VSPI really runs (`spi_get_actual_clock`).
- The ESP8266 code is unchanged. **SPI Probe** stays ESP8266-only: it drives ESP8266 registers, so the menu reads n/a on the ESP32 (`probeAvailable()`).
- Validation: the ESP8266 path is unchanged (`tests/ui/run.sh` rc=0). The ESP32 block passes a host syntax check against stubbed IDF types, but it is **not compiled with the ESP32 core and not run on hardware**. As before, the ESP32 build is not host-compilable. To check on the Lolin32:
  - it compiles;
  - the `[OLED2] SPI clock … VSPI runs … Hz` line appears;
  - a logic-analyzer capture decodes with `tools/analyzer_decode.py`: SCK on 18, SDA on 23, SCL on 19.
