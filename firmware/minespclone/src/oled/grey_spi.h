#pragma once
// Refactor v2 Phase 4: SPI FIFO + Timer1 (ESP8266) and SPI DMA (ESP32) transports, wiring helpers and session globals of device_oled_2bit_impl.h (code moved unchanged, same order). Included only from there.
namespace oled2 {
static bool active = false, demo = false;
static Settings cur = settingsDefault();               // settings of the running session
static uint8_t nsets = 1;
static uint8_t* bufs[2][MAX_PLANES] = {};               // bufs[0][0] = panel buffer (not owned)
static OledMenuCanvas canv[2][MAX_PLANES];
static uint8_t* stream_buf = nullptr;                   // heads, tail, mux and unpark transactions, page headers (SPI)
static PlaneStream stream;
static uint32_t planes_sent = 0, frames_drawn = 0;     // blocking transports count planes here (async: stream.planes_done)
static uint32_t stat_ms = 0, stat_planes = 0, stat_frames = 0;
static float plane_rate = 0.0f, frame_rate = 0.0f;
static bool spi_open = false;
static bool settings_loaded = false;
#define STREAM_FIXED (MAX_PLANES * SHEAD_CAP + TAIL_CAP + PRE_CAP + MID_CAP + MAX_PLANES * UNPARK_CAP)

// The wiring-specific pair: SPI header (D7/D6) or, V64ab, the I2S pins (GPIO3/GPIO2). spiAvailable() = either is wired
// (the name stays: every caller asks "is a fast transport possible"); it also tells the Transport row which family to cycle.
static bool spiWiring() {
#if OLED2_SPI_HW
  return displayOled2BitCapable();
#else
  return false;
#endif
}
static bool i2sWiring() { return OLED2_I2S_8266 && displayOledI2sCapable(); }
static bool spiAvailable() {
  const bool i2sw = i2sWiring();
  fast_family = i2sw ? FAM_I2S : FAM_SPI;
  return spiWiring() || i2sw;
}
// A saved SPI transport on I2S wiring (or the other way round) becomes the same kind in the board's family.
static uint8_t transportForBoard(uint8_t t) {
  if (t == T_I2C || !spiAvailable()) return t;
  return transportForFamily(t);                         // V64ai: shared with the menu rows (oled_2bit_core.h)
}
static bool sessionActive() { return active; }
static bool demoActive() { return demo; }
// V63fh: flash text copied to a RAM buffer (one use per statement).
static const char* transportName(uint8_t t) {
  static char b[12]; copyP(b, sizeof b, t == T_SPI ? PSTR("SPI") : t == T_SPI_ASYNC ? PSTR("SPI async") : t == T_I2S ? PSTR("I2S") : t == T_I2S_ASYNC ? PSTR("I2S async") : PSTR("I2C")); return b;
}
// Three-letter tag for the HUD / menu status (a RAM copy, valid until the next call).
static const char* transportTag(uint8_t t) {
  static char b[4]; copyP(b, sizeof b, t == T_I2S_ASYNC ? PSTR("IAS") : t == T_SPI_ASYNC ? PSTR("ASY") : t == T_SPI ? PSTR("SPI") : t == T_I2S ? PSTR("I2S") : PSTR("I2C")); return b;
}
static const char DIALOG_OPT[3][7] PROGMEM = {"Yes", "No", "Cancel"};   // V63fh: was a pointer table + RAM texts
static Planes planesOf(uint8_t set) {
  Planes p; p.n = cur.bits;
  for (int k = 0; k < p.n; ++k) p.c[k] = &canv[set & 1][k];
  return p;
}
// Double buffering draws into the set the ISR is not showing; single buffering draws into the shown one (tearing).
// draw_override: the game demos render into a chosen set (the game renderer's pixels go through drawPlanes()).
static int8_t draw_override = -1;
static Planes drawPlanes() {
  if (draw_override >= 0) return planesOf((uint8_t)draw_override);
  return planesOf(nsets == 2 ? (uint8_t)(stream.set ^ 1) : 0);
}
static uint8_t shot_valid = 0;                          // screenshot demo: bit per plane set already rendered
static uint8_t game_clear = 0;                          // game demos: plane sets still holding another picture
static void clearAllPlanes() { for (uint8_t s = 0; s < nsets; ++s) planesOf(s).clear(); }
static uint32_t cyclesPerUs() {
#if OLED2_SPI_HW
  return ESP.getCpuFreqMHz();
#else
  return 1;
#endif
}
static uint32_t nowCycles() {
#if OLED2_SPI_HW
  return ESP.getCycleCount();
#else
  return micros();
#endif
}

// ---------------------------------------------------------------- SPI FIFO (ESP8266) ----------------------------------
#if OLED2_SPI_8266
static volatile bool spi_async_running = false;
static IRAM_ATTR void spiLoad(const uint8_t* bytes, size_t n) {
  uint32_t fifo[16] = {};                               // V63fb: the bits after the chunk are 0 (both lines low), so
  uint8_t* f = (uint8_t*)fifo;                          // the trailing-edge state is the same whatever the FIFO held
  for (size_t i = 0; i < n; ++i) f[i] = bytes[i];
  const size_t words = (n + 3) / 4;
  for (size_t i = 0; i < words + (words < 16 ? 1 : 0); ++i) (&SPI1W0)[i] = fifo[i];
  SPI1U1 = (SPI1U1 & ~(SPIMMOSI << SPILMOSI)) | (((uint32_t)(n * 8 - 1) & SPIMMOSI) << SPILMOSI);
  SPI1CMD |= SPIBUSY;
}
static ChunkPrefetch spi_next;                          // V63ef: built while the previous chunk is on the wire
static uint32_t spi_chunk_cycles = 0;                   // CPU cycles one full chunk takes on the wire
// Loads the next chunk when the SPI is idle, then builds the one after it. Returns false once the stream is finished
// (holding still returns true).
static IRAM_ATTR bool spiPump() {
  if (SPI1CMD & SPIBUSY) return true;
  const uint32_t now = ESP.getCycleCount();
  spi_next.fill(stream, now);                           // nothing prebuilt (start, or a hold was pending): build now
  if (!spi_next.n) return !stream.finished;
  spiLoad(spi_next.buf, spi_next.n);
  spi_next.n = 0;
  spi_next.fill(stream, now + spi_chunk_cycles);        // next chunk starts when this one ends
  return true;
}
static IRAM_ATTR void spiTimerIsr() {
  // The timer period is a chunk + 4 us, so the SPI is normally idle here; interrupt jitter can leave a few us, so
  // wait (bounded) instead of skipping a whole period.
  const uint32_t t0 = ESP.getCycleCount();
  while ((SPI1CMD & SPIBUSY) && (uint32_t)(ESP.getCycleCount() - t0) < 30UL * (F_CPU / 1000000UL)) {}
  if (!spiPump()) { timer1_disable(); spi_async_running = false; }
}
static void spiWaitIdle() { while (SPI1CMD & SPIBUSY) {} }
static void spiSendRaw(const uint8_t* b, size_t n) {
  for (size_t i = 0; i < n; i += 63) { spiWaitIdle(); spiLoad(b + i, n - i < 63 ? n - i : 63); }   // V63fb: whole blocks
  spiWaitIdle();
}
static bool spiOpen() {
  SPI.begin();
  SPI.setFrequency(spiClockHz(cur.spi_clock));          // an exact 80 MHz / n (V63ff), so the core finds it exactly
  { const uint32_t r = SPI1CLK;                          // V63ff: what the hardware really runs
    const uint32_t div = (r & 0x80000000UL) ? 1UL : (((r >> 18) & 0x1FFFUL) + 1UL) * (((r >> 12) & 0x3FUL) + 1UL);
    platformLog("[OLED2] SPI clock 80 MHz / %u requested, SPI1CLK %08lX = 80 MHz / %lu = %lu Hz\n", (unsigned)spiClockDiv(cur.spi_clock),
                (unsigned long)r, (unsigned long)div, (unsigned long)(80000000UL / div)); }
  SPI.setDataMode(SPI_MODE0);
  SPI.setBitOrder(MSBFIRST);
  SPI1U |= (1u << 12);                                  // SPI_FWRITE_DUAL: MOSI and MISO both carry data
  uint8_t idle[BLOCK]; PhaseWriter w; w.reset(idle, sizeof idle); w.idleBlock();
  spiSendRaw(idle, sizeof idle);                        // bus idle (both lines high) before the first START
  spi_open = true;
  return true;
}
static void spiAsyncStop() {
  if (!spi_async_running) return;
  stream.requestStop();
  const uint32_t t0 = millis();
  while (spi_async_running && millis() - t0 < 300U) yield();
  timer1_disable(); timer1_detachInterrupt();
  spi_async_running = false;
  spiWaitIdle();
}
static void spiClose() {
  if (!spi_open) return;
  spiAsyncStop();
  spiWaitIdle();
  SPI1U &= ~(1u << 12);
  SPI.end();
  spi_open = false;
}
// One chunk of 64 stream bytes = 256 phases = 256 SPI clocks in dual mode; the timer fires a little after.
// V63ff: at least 20 us (as at 16 MHz before): faster clocks finish a chunk sooner but the interrupt rate stays bounded.
static uint32_t spiChunkUs() { const uint32_t us = 252UL * 1000000UL / spiClockHz(cur.spi_clock) + 4UL; return us < 20UL ? 20UL : us; }
static void spiPrepare() {
  spi_next.reset();
  spi_chunk_cycles = (uint32_t)((uint64_t)252U * (F_CPU / 1000000UL) * 1000000ULL / spiClockHz(cur.spi_clock));
}
static void spiAsyncStart() {
  if (spi_async_running) return;
  stream.begin(true, 0);
  spiPrepare();
  spi_async_running = true;
  timer1_attachInterrupt(spiTimerIsr);
  timer1_enable(TIM_DIV1, TIM_EDGE, TIM_LOOP);
  timer1_write(spiChunkUs() * 80UL);                    // 80 MHz timer clock
}
static void spiSendAll() {
  stream.begin(false, stream.nplanes);
  spiPrepare();
  // V63ei: during a long plane-time hold the SPI is idle and nothing is pending: yield then (watchdog, Wi-Fi).
  while (spiPump()) { if (stream.holding && !spi_next.n && !(SPI1CMD & SPIBUSY)) yield(); }
  spiWaitIdle();
}
#elif OLED2_SPI_ESP32
// ---------------------------------------------------------------- SPI DMA (ESP32, V63fm) ------------------------------
// The same phase stream (7-byte blocks, oled_2bit_core.h) on the classic ESP32's VSPI in dual-output half-duplex mode:
// SCK 18, MOSI 23 = SDA, MISO 19 = SCL (the "SPI header" wiring of displayDetect, IOMUX pins: any 80 MHz / n clock).
// Chunks are up to 4032 bytes (576 blocks, ~16k phases) sent by DMA, two in flight, so the only gaps are between
// transactions; every chunk still ends at a block boundary, which is what makes a gap harmless (V63fb/V63fd).
// "SPI async" runs the stream in a FreeRTOS task on core 0; "SPI" runs the same loop in the caller.
// Holds (plane time, mux park, start line) are timed from when each chunk will reach the wire, as on the ESP8266.
static const size_t ESP_CHUNK = 4032;                   // multiple of BLOCK (7), under the 4092-byte DMA descriptor
static spi_device_handle_t spi_dev = nullptr;
static uint8_t* spi_dma[2] = {nullptr, nullptr};
static volatile bool spi_async_running = false;
static TaskHandle_t spi_task = nullptr;
static uint32_t spi_cyc_per_byte = 0;                   // CPU cycles one stream byte (4 phases) takes on the wire
static uint32_t spi_wire_end = 0;                       // cycle count when the queued data will have left
static uint8_t spi_inflight = 0, spi_slot = 0;
static spi_transaction_t spi_tr[2];
static void spiWaitOne() {
  spi_transaction_t* r = nullptr;
  if (spi_inflight && spi_device_get_trans_result(spi_dev, &r, portMAX_DELAY) == ESP_OK) --spi_inflight;
}
static void spiWaitIdle() { while (spi_inflight) spiWaitOne(); }
static void spiQueue(const uint8_t* b, size_t n) {
  if (spi_inflight == 2) spiWaitOne();
  spi_transaction_t& t = spi_tr[spi_slot]; memset(&t, 0, sizeof t);
  t.flags = SPI_TRANS_MODE_DIO;                         // both data lines out: 2 bits per clock
  t.length = n * 8; t.tx_buffer = b;
  if (spi_device_queue_trans(spi_dev, &t, portMAX_DELAY) == ESP_OK) ++spi_inflight;
  spi_slot ^= 1;
}
static void spiSendRaw(const uint8_t* b, size_t n) {   // blocking (setup stream); whole blocks per transaction
  spiWaitIdle();
  for (size_t i = 0; i < n; ) {
    const size_t m = n - i < ESP_CHUNK ? n - i : ESP_CHUNK;
    memcpy(spi_dma[spi_slot], b + i, m); spiQueue(spi_dma[spi_slot], m); spiWaitIdle(); i += m;
  }
}
static bool spiOpen() {
  if (!spi_dma[0]) for (int k = 0; k < 2; ++k) spi_dma[k] = (uint8_t*)heap_caps_malloc(ESP_CHUNK, MALLOC_CAP_DMA);
  if (!spi_dma[0] || !spi_dma[1]) { platformLog("[OLED2] ERROR | no DMA memory for the SPI transport\n"); return false; }
  spi_bus_config_t bus; memset(&bus, 0, sizeof bus);
  bus.mosi_io_num = MINESPCLONE_OLED_SPECIAL_SDA; bus.miso_io_num = MINESPCLONE_OLED_SPECIAL_SCL; bus.sclk_io_num = LCD_SCK;
  bus.quadwp_io_num = -1; bus.quadhd_io_num = -1; bus.max_transfer_sz = (int)ESP_CHUNK;
  if (spi_bus_initialize(SPI3_HOST, &bus, SPI_DMA_CH_AUTO) != ESP_OK) { platformLog("[OLED2] ERROR | VSPI bus init failed\n"); return false; }
  spi_device_interface_config_t dev; memset(&dev, 0, sizeof dev);
  dev.mode = 0; dev.clock_speed_hz = (int)spiClockHz(cur.spi_clock); dev.spics_io_num = -1; dev.queue_size = 2;
  dev.flags = SPI_DEVICE_HALFDUPLEX;                    // needed for dual output
  if (spi_bus_add_device(SPI3_HOST, &dev, &spi_dev) != ESP_OK) {
    spi_bus_free(SPI3_HOST); platformLog("[OLED2] ERROR | VSPI device add failed\n"); return false;
  }
  platformLog("[OLED2] SPI clock 80 MHz / %u requested, VSPI runs %d Hz (DMA, dual output, SCK %d MOSI/SDA %d MISO/SCL %d)\n",
              (unsigned)spiClockDiv(cur.spi_clock), spi_get_actual_clock(80000000, (int)spiClockHz(cur.spi_clock), 128),
              (int)LCD_SCK, (int)MINESPCLONE_OLED_SPECIAL_SDA, (int)MINESPCLONE_OLED_SPECIAL_SCL);
  spi_inflight = 0; spi_slot = 0;
  uint8_t idle[BLOCK]; PhaseWriter w; w.reset(idle, sizeof idle); w.idleBlock();
  spiSendRaw(idle, sizeof idle);                        // bus idle (both lines high) before the first START
  spi_open = true;
  return true;
}
static void spiPrepare() {
  spi_cyc_per_byte = (uint32_t)((uint64_t)4U * ESP.getCpuFreqMHz() * 1000000ULL / spiClockHz(cur.spi_clock));
  spi_wire_end = ESP.getCycleCount();
}
// Runs the stream until it finishes (or is stopped): fill the free DMA buffer with whole blocks, timed from when it
// will start on the wire, and queue it. While a hold has nothing to send it spins briefly, blocking every 2 ms so the
// core's idle task (and the task watchdog) still run.
static void spiRun() {
  uint32_t spin_since = 0;
  while (!stream.finished) {
    if (spi_inflight == 2) spiWaitOne();
    const uint32_t now = ESP.getCycleCount();
    const uint32_t start = (int32_t)(spi_wire_end - now) > 0 ? spi_wire_end : now;
    const size_t n = stream.next(spi_dma[spi_slot], ESP_CHUNK, start);
    if (!n) {
      if (stream.finished) break;
      if (!spin_since) spin_since = now;
      if ((uint32_t)(now - spin_since) > 2000UL * ESP.getCpuFreqMHz()) { vTaskDelay(1); spin_since = 0; }
      else delayMicroseconds(20);
      continue;
    }
    spin_since = 0;
    spi_wire_end = start + (uint32_t)n * spi_cyc_per_byte;
    spiQueue(spi_dma[spi_slot], n);
  }
  spiWaitIdle();
}
static void spiTask(void*) {
  spiRun();
  spi_async_running = false;
  spi_task = nullptr;
  vTaskDelete(nullptr);
}
static void spiAsyncStart() {
  if (spi_async_running) return;
  stream.begin(true, 0);
  spiPrepare();
  spi_async_running = true;
  if (xTaskCreatePinnedToCore(spiTask, "oled2spi", 4096, nullptr, 2, &spi_task, 0) != pdPASS) {
    spi_async_running = false; platformLog("[OLED2] ERROR | SPI task not started\n");
  }
}
static void spiAsyncStop() {
  if (!spi_async_running) return;
  stream.requestStop();
  const uint32_t t0 = millis();
  while (spi_async_running && millis() - t0 < 300U) delay(1);
  if (spi_async_running && spi_task) { vTaskDelete(spi_task); spi_task = nullptr; spi_async_running = false; }
  spiWaitIdle();
}
static void spiClose() {
  if (!spi_open) return;
  spiAsyncStop();
  spiWaitIdle();
  if (spi_dev) { spi_bus_remove_device(spi_dev); spi_dev = nullptr; }
  spi_bus_free(SPI3_HOST);
  lgfx::i2c::release(0);                                // so the panel init that follows sets the I2C pins up again
  spi_open = false;
}
static void spiSendAll() {
  stream.begin(false, stream.nplanes);
  spiPrepare();
  spiRun();
}
#else
static volatile bool spi_async_running = false;
static bool spiOpen() { return false; }
static void spiClose() {}
static void spiAsyncStop() {}
static void spiAsyncStart() {}
static void spiSendAll() {}
static void spiSendRaw(const uint8_t*, size_t) {}
#endif

}  // namespace oled2
