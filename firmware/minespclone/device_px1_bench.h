#pragma once
// V63dk: Others > Experimental > Benchmark PX1-K. Runs every log-writer option (V63dl: plus the word scan) on the device itself and saves the
// numbers to /logs/px1bench.txt (also printed to the serial port and, when logging is on, the next session log):
//   - plain text and each PX1 window x table (Scan, 256, 512, 1024 B): output size, writer heap, encode time (per
//     block average and worst), flash write time (per block average and worst, plus the final flush and close),
//     and a read-back check through the normal LogReader (its time too).
// Input: up to 32 KB of text from the newest session logs (the open one is closed first), topped up with built-in
// log-like lines if there is not enough. Work is done a little per loop() call (filesServiceOps style), so the menu
// stays live; leaving the Experimental page or selecting the row again stops it. Logging is paused while it runs.
// Included by device_ui.h right after device_log.h (single translation unit).

#include <new>

namespace px1bench {

static const uint32_t TEXT_BYTES = 32768;                         // input text per run
// V63dn: file names are built in a stack buffer from flash formats (no RAM literals).
enum PathId : uint8_t { P_SRC, P_OUT, P_RAW, P_RESULT };
struct PathBuf { char s[32]; operator const char*() const { return s; } };
static PathBuf path(PathId id) {
  PathBuf b;
  switch (id) {
    case P_SRC: platformSnprintf(b.s, sizeof b.s, "/logs/px1bench_src.txt"); break;
    case P_OUT: platformSnprintf(b.s, sizeof b.s, "/logs/px1bench_out.px1"); break;   // .px1: LogReader decodes it
    case P_RAW: platformSnprintf(b.s, sizeof b.s, "/logs/px1bench_out.bin"); break;   // the plain-text run
    default: platformSnprintf(b.s, sizeof b.s, "/logs/px1bench.txt"); break;
  }
  return b;
}
// Why a run stopped or failed (V63dn: a code, turned into text with flash formats when shown).
enum Why : uint8_t { W_NONE, W_MENU, W_LEFT_PAGE, W_NO_FS, W_NO_FLASH, W_NO_INPUT, W_NO_FILES, W_NO_HEAP };
static void whyText(uint8_t why, char* out, size_t n) {
  switch (why) {
    case W_MENU: platformSnprintf(out, n, "stopped from the menu"); break;
    case W_LEFT_PAGE: platformSnprintf(out, n, "left the Experimental page"); break;
    case W_NO_FS: platformSnprintf(out, n, "no file system"); break;
    case W_NO_FLASH: platformSnprintf(out, n, "not enough free flash"); break;
    case W_NO_INPUT: platformSnprintf(out, n, "cannot create the input file"); break;
    case W_NO_FILES: platformSnprintf(out, n, "cannot open the benchmark files"); break;
    case W_NO_HEAP: platformSnprintf(out, n, "not enough heap"); break;
    default: if (n) out[0] = '\0'; break;
  }
}
static const uint32_t STEP_US = 15000;                            // work per loop() call
static const uint16_t STEP_BLOCKS = 16;                           // and at most this many 256 B blocks
// Plain text, every window x table, then (V63dl) the word scan at each window: same output as Scan, timed separately.
static const uint8_t RUNS = 1 + LOG_PX1_WINDOW_COUNT * LOG_PX1_TABLE_COUNT + LOG_PX1_WINDOW_COUNT;

enum Phase : uint8_t { IDLE, SOURCE, RUN, VERIFY, DONE, FAILED, STOPPED };

struct Result {
  uint32_t out, heap, freeBefore, freeAfter;
  uint32_t encUs, encMax, wrUs, wrMax, closeUs, verUs;
  uint16_t blocks;
  bool allocOk, verifyOk;
};

struct State {
  Phase phase;
  uint8_t run;                 // 0 = plain text, then window-major combinations
  uint8_t srcIndex;            // next entry of menu_log_files to read
  bool resumeLog;              // Log to Flash was on: start a new session when done
  bool srcOpen;
  uint32_t textBytes, fromLogs, pos;
  uint32_t lcg;                // synthetic filler
  uint32_t t0Ms;
  LogPx1Writer* w;
  Result r;
  uint8_t why;                 // FAILED / STOPPED reason (Why)
};
static State st = {};
// V63dt: the files, the log reader and the copy buffer live only while the benchmark runs (were ~430 B of static RAM).
struct Work { File src_file, out_file; LogReader reader; uint8_t buf[px1::CHUNK]; };
static Work* wk = nullptr;

static inline bool running() { return st.phase == SOURCE || st.phase == RUN || st.phase == VERIFY; }
// Run 1.. -> window, table, word scan (the last LOG_PX1_WINDOW_COUNT runs are Scan with the word scan).
static inline bool runConfig(uint8_t run, uint8_t& wi, uint8_t& ti) {
  const uint8_t grid = LOG_PX1_WINDOW_COUNT * LOG_PX1_TABLE_COUNT;
  if (run > grid) { wi = (uint8_t)(run - grid - 1U); ti = LOG_PX1_TABLE_SCAN; return true; }
  wi = (uint8_t)((run - 1U) / LOG_PX1_TABLE_COUNT); ti = (uint8_t)((run - 1U) % LOG_PX1_TABLE_COUNT);
  return false;
}
static inline const char* runTableName(uint8_t run, char* out, size_t n) {
  uint8_t wi = 0, ti = 0;
  if (runConfig(run, wi, ti)) { platformSnprintf(out, n, "scan-w"); return out; }
  return logPx1TableName(ti, out, n);
}

static void resultLine(const char* line) {
  File f = LittleFS.open(path(P_RESULT), "a");
  if (f) { f.write((const uint8_t*)line, strlen(line)); f.close(); }
}

// Built-in log-like text, used only when the saved logs hold less than TEXT_BYTES.
static size_t syntheticLine(char* out, size_t n) {
  st.lcg = st.lcg * 1103515245UL + 12345UL; const uint32_t a = st.lcg >> 8;
  st.lcg = st.lcg * 1103515245UL + 12345UL; const uint32_t b = st.lcg >> 8;
  switch (a % 4U) {
    case 0: return (size_t)platformSnprintf(out, n, "[chunk] generated %lu,%lu,%lu region %lu,%lu in %lu us\n", (unsigned long)(b % 9U),
                                            (unsigned long)(b / 9U % 4U), (unsigned long)(b / 36U % 9U), (unsigned long)(a / 4U % 3U),
                                            (unsigned long)(a / 12U % 3U), (unsigned long)(b % 20000U));
    case 1: return (size_t)platformSnprintf(out, n, "[slot] chunk %lu,%lu,%lu at slot %lu\n", (unsigned long)(b % 9U),
                                            (unsigned long)(b / 9U % 4U), (unsigned long)(b / 36U % 9U), (unsigned long)(a % 20U));
    case 2: return (size_t)platformSnprintf(out, n, "[FPS] %lu.%lu fps | frame %lu.%lu ms avg\n", (unsigned long)(b % 30U),
                                            (unsigned long)(a % 10U), (unsigned long)(b % 90U), (unsigned long)(a / 10U % 10U));
    default: return (size_t)platformSnprintf(out, n, "[HEAP] free=%lu maxBlock=%lu\n", (unsigned long)(b % 30000U), (unsigned long)(a % 20000U));
  }
}

static void freeWriter() { if (st.w) { free(st.w); st.w = nullptr; } }
static void cleanup(bool keepResults) {
  freeWriter();
  if (wk) {
    wk->reader.close();
    if (wk->src_file) wk->src_file.close();
    if (wk->out_file) wk->out_file.close();
    delete wk; wk = nullptr;
  }
  st.srcOpen = false;
  LittleFS.remove(path(P_SRC)); LittleFS.remove(path(P_OUT)); LittleFS.remove(path(P_RAW));
  if (!keepResults) LittleFS.remove(path(P_RESULT));
}
// Logging back as it was; the results go into the new session (and to serial) through platformLog.
static void finish(Phase phase, uint8_t why) {
  cleanup(true);
  st.phase = phase;
  st.why = why;
  menu_log_record_enabled = st.resumeLog;
  if (st.resumeLog) menuLogStartSession();
  if (phase == DONE) {
    File f = LittleFS.open(path(P_RESULT), "r");
    if (f) {
      char line[200]; size_t n = 0; int c;
      while ((c = f.read()) >= 0) {
        if (c != '\n') line[n++] = (char)c;
        if (c == '\n' || n + 2 >= sizeof line) { line[n++] = '\n'; line[n] = '\0'; platformLog("%s", line); n = 0; }
      }
      f.close();
    }
    platformLog("[PX1B] done in %lu ms; results in %s\n", (unsigned long)(millis() - st.t0Ms), (const char*)path(P_RESULT));
  } else {
    char w[48]; whyText(st.why, w, sizeof w);
    if (phase == STOPPED) platformLog("[PX1B] stopped: %s\n", w); else platformLog("[PX1B] failed: %s\n", w);
  }
  menu_dirty = true;
}

static void start() {
  if (running()) return;
  st = State{}; st.lcg = 0x1234567UL; st.t0Ms = millis();
  if (!fs_ready) { st.phase = FAILED; st.why = W_NO_FS; menu_dirty = true; return; }
  if (flashguard::freeBytes() < 2U * TEXT_BYTES + MINESPCLONE_FLASH_LOG_RESERVE) {
    st.phase = FAILED; st.why = W_NO_FLASH; menu_dirty = true; return;
  }
  st.resumeLog = menu_log_record_enabled;
  menuLogCloseRecorder();                 // its text becomes part of the input; its writer's heap is free again
  menu_log_record_enabled = false;
  menuLogRefreshFiles();
  LittleFS.remove(path(P_RESULT));
  wk = new (std::nothrow) Work();
  if (!wk) { finish(FAILED, W_NO_HEAP); return; }
  wk->src_file = LittleFS.open(path(P_SRC), "w");
  if (!wk->src_file) { finish(FAILED, W_NO_INPUT); return; }
  st.phase = SOURCE;
  platformSerialPrintf("[PX1B] collecting up to %lu B of log text\n", (unsigned long)TEXT_BYTES);
  menu_dirty = true;
}

static void stop(uint8_t why) { if (running()) finish(STOPPED, why); }

// SOURCE: newest session logs, decoded, into one plain file; synthetic lines after them if needed.
static void stepSource(uint32_t t0) {
  while (st.textBytes < TEXT_BYTES && (uint32_t)(platformMicros() - t0) < STEP_US) {
    if (!st.srcOpen) {
      if (st.srcIndex < menu_log_file_count) {
        char path[48]; platformSnprintf(path, sizeof path, "/logs/%s", menu_log_files[st.srcIndex++]);
        st.srcOpen = wk->reader.open(path);
        continue;
      }
      // No more logs: fill with built-in lines.
      char line[96]; const size_t n = syntheticLine(line, sizeof line);
      const size_t take = n < TEXT_BYTES - st.textBytes ? n : TEXT_BYTES - st.textBytes;
      wk->src_file.write((const uint8_t*)line, take); st.textBytes += (uint32_t)take;
      continue;
    }
    size_t n = 0; int c = 0;
    while (n < sizeof wk->buf && st.textBytes + n < TEXT_BYTES && (c = wk->reader.read()) >= 0) wk->buf[n++] = (uint8_t)c;
    if (n) { wk->src_file.write(wk->buf, n); st.textBytes += (uint32_t)n; st.fromLogs += (uint32_t)n; }
    if (c < 0 || !n) { wk->reader.close(); st.srcOpen = false; }
    platformYield();
  }
  if (st.textBytes < TEXT_BYTES) return;
  wk->reader.close(); st.srcOpen = false; wk->src_file.close();
  char line[200];
  platformSnprintf(line, sizeof line,
                   "[PX1B] Minespclone %s, CPU %lu MHz, free heap %lu B, input %lu B (%lu B from %u saved logs, %lu B built-in)\n",
                   MINESPCLONE_VERSION, (unsigned long)ESP.getCpuFreqMHz(), (unsigned long)platformFreeHeap(), (unsigned long)st.textBytes,
                   (unsigned long)st.fromLogs, (unsigned)st.srcIndex, (unsigned long)(st.textBytes - st.fromLogs));
  resultLine(line);
  platformSnprintf(line, sizeof line, "[PX1B] window table: out B (%% of text), writer heap B (free before/after), "
                   "encode avg/max us per block, flash write avg/max us per block + close us, read-back us\n");
  resultLine(line);
  st.phase = RUN; st.run = 0; st.pos = 0; st.r = Result{};
  menu_dirty = true;
}

static bool openRun() {
  st.r = Result{};
  wk->src_file = LittleFS.open(path(P_SRC), "r");
  if (!wk->src_file) return false;
  st.r.freeBefore = platformFreeHeap();
  if (st.run) {
    uint8_t wi = 0, ti = 0; const bool word = runConfig(st.run, wi, ti);
    st.r.heap = logPx1WriterBytesFor(wi, ti);
    st.w = (LogPx1Writer*)malloc(st.r.heap);
    st.r.freeAfter = platformFreeHeap();
    if (!st.w) { st.r.allocOk = false; wk->src_file.close(); return true; }
    st.r.allocOk = true;
    st.w->window = LOG_PX1_WINDOWS[wi]; st.w->table = ti;
    // "scan" rows: the byte scan (ways 0); "scan-w" rows: the word scan (ways 1, what Log storage uses since V63dq).
    st.w->enc.attach((uint8_t*)(st.w + 1), st.w->window, LOG_PX1_TABLES[ti].sets,
                     word ? 1U : ti == LOG_PX1_TABLE_SCAN ? 0U : LOG_PX1_TABLES[ti].ways);
    st.w->enc.reset();
    px1::fileHeader(st.w->hdr, st.w->window);
    wk->out_file = LittleFS.open(path(P_OUT), "w");
    if (!wk->out_file) return false;
    wk->out_file.write(st.w->hdr, sizeof st.w->hdr); st.r.out = sizeof st.w->hdr;
  } else {
    st.r.allocOk = true; st.r.freeAfter = st.r.freeBefore;
    wk->out_file = LittleFS.open(path(P_RAW), "w");
    if (!wk->out_file) return false;
  }
  st.pos = 0;
  return true;
}
static void timedWrite(const uint8_t* p, uint32_t n) {
  const uint32_t t = platformMicros();
  wk->out_file.write(p, n);
  const uint32_t us = platformMicros() - t;
  st.r.wrUs += us; if (us > st.r.wrMax) st.r.wrMax = us; st.r.out += n;
}
static void encodeAndWrite() {
  const uint32_t t = platformMicros();
  const uint32_t n = st.w->enc.encodeBlock(st.w->blk);
  const uint32_t us = platformMicros() - t;
  if (!n) return;
  st.r.encUs += us; if (us > st.r.encMax) st.r.encMax = us; ++st.r.blocks;
  timedWrite(st.w->blk, n);
}

static void endRun() {
  if (st.r.allocOk) {
    if (st.w) encodeAndWrite();
    const uint32_t t = platformMicros();
    wk->out_file.flush(); wk->out_file.close();
    st.r.closeUs = platformMicros() - t;
  }
  wk->src_file.close();
  freeWriter();
  if (st.run && st.r.allocOk) { st.phase = VERIFY; st.pos = 0; return; }
  st.r.verifyOk = !st.run;   // plain text: nothing to decode
}

static void reportRun() {
  char line[220], tn[8]; const uint32_t blocks = st.r.blocks ? st.r.blocks : 1U;
  const uint32_t pct100 = st.textBytes ? (uint32_t)((uint64_t)st.r.out * 10000ULL / st.textBytes) : 0U;
  if (!st.run) {
    platformSnprintf(line, sizeof line, "[PX1B] plain text: %lu B (100%%), flash write avg %lu max %lu us per %u B + close %lu us\n",
                     (unsigned long)st.r.out, (unsigned long)(st.r.wrUs / (st.r.blocks ? st.r.blocks : 1U)), (unsigned long)st.r.wrMax,
                     (unsigned)px1::CHUNK, (unsigned long)st.r.closeUs);
  } else {
    uint8_t wi = 0, ti = 0; runConfig(st.run, wi, ti);
    if (!st.r.allocOk)
      platformSnprintf(line, sizeof line, "[PX1B] %4u %-6s : writer %lu B could not be allocated (free %lu B)\n",
                       (unsigned)LOG_PX1_WINDOWS[wi], runTableName(st.run, tn, sizeof tn), (unsigned long)st.r.heap, (unsigned long)st.r.freeBefore);
    else {
      size_t at = 0;
      platformAppendf(line, sizeof line, at,
                       "[PX1B] %4u %-6s : %lu B (%lu.%02lu%%), heap %lu B (%lu/%lu), enc %lu/%lu us, write %lu/%lu us + %lu us, read %lu us ",
                       (unsigned)LOG_PX1_WINDOWS[wi], runTableName(st.run, tn, sizeof tn), (unsigned long)st.r.out, (unsigned long)(pct100 / 100U),
                       (unsigned long)(pct100 % 100U), (unsigned long)st.r.heap, (unsigned long)st.r.freeBefore, (unsigned long)st.r.freeAfter,
                       (unsigned long)(st.r.encUs / blocks), (unsigned long)st.r.encMax, (unsigned long)(st.r.wrUs / blocks),
                       (unsigned long)st.r.wrMax, (unsigned long)st.r.closeUs, (unsigned long)st.r.verUs);
      if (st.r.verifyOk) platformAppendf(line, sizeof line, at, "ok\n"); else platformAppendf(line, sizeof line, at, "MISMATCH\n");
    }
  }
  resultLine(line);
  platformSerialPrintf("%s", line);
  LittleFS.remove(path(P_OUT)); LittleFS.remove(path(P_RAW));
  ++st.run; st.phase = RUN; st.pos = 0;
  menu_dirty = true;
  if (st.run >= RUNS) finish(DONE, W_NONE);
}

// RUN: one configuration, a few blocks per call. Plain text writes 256 B pieces, as the logger does without PX1.
static void stepRun(uint32_t t0) {
  if (st.pos == 0 && !wk->out_file) {
    if (!openRun()) { finish(FAILED, W_NO_FILES); return; }
    if (!st.r.allocOk) { reportRun(); return; }
  }
  for (uint16_t k = 0; k < STEP_BLOCKS && (uint32_t)(platformMicros() - t0) < STEP_US; ++k) {
    const int n = wk->src_file.read(wk->buf, sizeof wk->buf);
    if (n <= 0) { endRun(); if (st.phase == RUN) reportRun(); return; }
    st.pos += (uint32_t)n;
    if (!st.run) { timedWrite(wk->buf, (uint32_t)n); ++st.r.blocks; continue; }
    for (int i = 0; i < n;) {
      i += (int)st.w->enc.append(wk->buf + i, (uint32_t)(n - i));
      if (!st.w->enc.space()) encodeAndWrite();
    }
    platformYield();
  }
}

// VERIFY: the PX1 output through LogReader (as the viewer reads it), compared with the input. Timed as a whole.
static void stepVerify(uint32_t t0) {
  if (st.pos == 0 && !st.srcOpen) {
    if (!wk->reader.open(path(P_OUT))) { st.r.verifyOk = false; reportRun(); return; }
    wk->src_file = LittleFS.open(path(P_SRC), "r");
    st.srcOpen = true; st.r.verifyOk = true;
  }
  const uint32_t t = platformMicros();
  for (uint16_t k = 0; k < STEP_BLOCKS && (uint32_t)(platformMicros() - t0) < STEP_US; ++k) {
    const int n = wk->src_file.read(wk->buf, sizeof wk->buf);
    if (n <= 0) {
      if (wk->reader.read() >= 0) st.r.verifyOk = false;   // decoded more than the input
      st.r.verUs += platformMicros() - t;
      wk->reader.close(); wk->src_file.close(); st.srcOpen = false;
      reportRun(); return;
    }
    for (int i = 0; i < n; ++i) if (wk->reader.read() != wk->buf[i]) st.r.verifyOk = false;
    st.pos += (uint32_t)n;
    platformYield();
  }
  st.r.verUs += platformMicros() - t;
}

// Called from loop(). Stops if the user left the Experimental page.
static void service() {
  if (!running()) return;
  if (!wk) { finish(FAILED, W_NO_HEAP); return; }
  if (app_state != STATE_MENU_EXPERIMENTAL) { stop(W_LEFT_PAGE); return; }
  const uint32_t t0 = platformMicros();
  if (st.phase == SOURCE) stepSource(t0);
  else if (st.phase == RUN) stepRun(t0);
  else if (st.phase == VERIFY) stepVerify(t0);
}

}  // namespace px1bench
