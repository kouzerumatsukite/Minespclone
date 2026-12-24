#pragma once
// V63gf: log conversion. Compress (.txt -> .px1), recompress (.px1 -> .px1 with the best window and table that fit the
// heap now; kept only when smaller), uncompress (.px1 -> .txt). Either every matching session log, or one picked file.
// Work is done a slice per loop() call (like the PX1 benchmark), so the screen keeps updating:
//   each file is written to /logs/convert_tmp.px1 (or .txt: LogReader picks the decoder by extension), then (PX1 output) decoded back and checked (text length + FNV-1a of the
//   text) before the original is removed and the new file takes its name (same session number, new extension).
// Never touches the session being recorded. Stops (keeping the original) when flash would drop under the log reserve.
// Included by device_ui.h after device_px1_bench.h; logconv::service() runs from appLoop.

#include <new>

namespace logconv {

enum Op : uint8_t { OP_COMPRESS, OP_RECOMPRESS, OP_UNCOMPRESS };
enum Phase : uint8_t { IDLE, RUN, DONE, FAILED, STOPPED };
enum Why : uint8_t { W_NONE, W_CANCEL, W_NO_FS, W_NO_HEAP, W_NO_FLASH, W_WRITE, W_VERIFY, W_NOTHING };
enum Step : uint8_t { S_NEXT, S_CONVERT, S_VERIFY };

static const uint32_t STEP_US = 15000;                   // work per loop() call
static const uint16_t STEP_CHUNKS = 48;                  // and at most this many 128 B reads / 256 B checks
static const char TMP_PX1[] PROGMEM = "/logs/convert_tmp.px1";
static const char TMP_TXT[] PROGMEM = "/logs/convert_tmp.txt";

struct State {
  Phase phase = IDLE; Op op = OP_COMPRESS; Why why = W_NONE; Step step = S_NEXT;
  bool single = false; uint32_t singleId = 0;
  uint16_t filesTotal = 0, filesDone = 0, kept = 0, skipped = 0;
  uint32_t allIn = 0, allInDone = 0, allOut = 0;       // source bytes in total / done; output bytes written
  uint32_t lastId = 0;                                   // files are taken in session-number order
  uint32_t fileId = 0, fileIn = 0, fileInPos = 0, fileOut = 0;
  uint8_t window = 0, table = 0;                         // PX1 choice for this job (compress / recompress)
};
static State st;

struct Work {
  LogReader r;                                           // source (or the temp file while verifying)
  File out;
  LogPx1Writer* w = nullptr;
  uint32_t text = 0, hash = 2166136261UL;                // text written: length and FNV-1a, for the check
  uint32_t vText = 0, vHash = 2166136261UL;
  uint8_t buf[128];
};
static Work* wk = nullptr;

static bool running() { return st.phase == RUN; }
static bool visible() { return st.phase != IDLE; }       // the progress / result screen is up
static bool srcPx1() { return st.op != OP_COMPRESS; }

static void path(char* out, size_t n, uint32_t id, bool px1) {
  platformSnprintf(out, n, "/logs/session_%06lu.%s", (unsigned long)id, px1 ? "px1" : "txt");
}
static void tmpPath(char* out, size_t n) { platformFlashCopy(out, n, st.op == OP_UNCOMPRESS ? TMP_TXT : TMP_PX1); }
static bool isOpenSession(uint32_t id, bool px1) {
  char p[40]; path(p, sizeof p, id, px1);
  return menu_log_record_path[0] && strcmp(p, menu_log_record_path) == 0;
}

// Next matching session after `after` (smallest id), with its size. With count/sum: every matching file instead.
static bool scan(bool px1, uint32_t after, uint32_t* nextId, uint32_t* nextSize, uint16_t* count, uint32_t* sum) {
  bool found = false; uint32_t best = 0, bestSize = 0;
  auto visit = [&](const String& name, uint32_t size) {
    uint32_t id = 0;
    if (!menuLogSessionId(name, id) || name.endsWith(".px1") != px1 || isOpenSession(id, px1)) return;
    if (st.single && id != st.singleId) return;
    if (count) { ++*count; *sum += size; }
    if (id > after && (!found || id < best)) { found = true; best = id; bestSize = size; }
  };
#if defined(ESP32)
  File dir = LittleFS.open(MENU_LOG_DIR);
  if (dir) {
    for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
      String name = f.path(); const uint32_t size = (uint32_t)f.size(); f.close();
      const int slash = name.lastIndexOf('/'); if (slash >= 0) name = name.substring(slash + 1);
      visit(name, size);
    }
    dir.close();
  }
#else
  Dir dir = LittleFS.openDir(MENU_LOG_DIR);
  while (dir.next()) visit(dir.fileName(), (uint32_t)dir.fileSize());
#endif
  if (nextId) *nextId = best;
  if (nextSize) *nextSize = bestSize;
  return found;
}

// The PX1 window and table for this job: the smallest output among those whose writer fits a third of the free heap
// (the decoder of a .px1 source and the file buffers need the rest); else the smallest writer if that fits at all.
static bool choosePx1(uint8_t& wi, uint8_t& ti) {
  const uint32_t freeHeap = platformFreeHeap(), budget = freeHeap / 3U;
  int bw = -1, bt = -1;
  for (uint8_t w = 0; w < LOG_PX1_WINDOW_COUNT; ++w)
    for (uint8_t t = 0; t < LOG_PX1_TABLE_COUNT; ++t)
      if (logPx1WriterBytesFor(w, t) <= budget && (bw < 0 || LOG_PX1_PERCENT[w][t] < LOG_PX1_PERCENT[bw][bt])) { bw = w; bt = t; }
  if (bw < 0) {
    if (logPx1WriterBytesFor(0, LOG_PX1_TABLE_SCAN) + 8192U > freeHeap) return false;
    bw = 0; bt = LOG_PX1_TABLE_SCAN;
  }
  wi = (uint8_t)bw; ti = (uint8_t)bt;
  return true;
}

static void freeWork() {
  if (!wk) return;
  wk->r.close();
  if (wk->out) wk->out.close();
  free(wk->w);
  delete wk; wk = nullptr;
}
static void dropTmp() {
  char t[24];
  platformFlashCopy(t, sizeof t, TMP_PX1); if (LittleFS.exists(t)) LittleFS.remove(t);
  platformFlashCopy(t, sizeof t, TMP_TXT); if (LittleFS.exists(t)) LittleFS.remove(t);
}

static void finish(Phase p, Why why) {
  freeWork();
  if (p != DONE) dropTmp();
  st.phase = p; st.why = why;
  platformLog("[LOG] convert %s: %u of %u files, %lu B -> %lu B (kept %u, skipped %u)\n",
              p == DONE ? "done" : p == STOPPED ? "stopped" : "failed", (unsigned)st.filesDone, (unsigned)st.filesTotal,
              (unsigned long)st.allInDone, (unsigned long)st.allOut, (unsigned)st.kept, (unsigned)st.skipped);
  menuLogRefreshFiles(); menuLogRefreshUsage();
  menu_dirty = true;
}

// Start a job. single: only session `id` (its extension decides compress vs recompress for OP_COMPRESS picks).
static bool start(Op op, bool single = false, uint32_t id = 0) {
  if (running()) return false;
  st = State{};
  st.op = op; st.single = single; st.singleId = id; st.phase = RUN; st.step = S_NEXT;
  if (!fs_ready || !menuLogEnsureDirectory()) { finish(FAILED, W_NO_FS); return false; }
  scan(srcPx1(), 0, nullptr, nullptr, &st.filesTotal, &st.allIn);
  if (!st.filesTotal) { finish(DONE, W_NOTHING); return false; }
  if (op != OP_UNCOMPRESS && !choosePx1(st.window, st.table)) { finish(FAILED, W_NO_HEAP); return false; }
  wk = new (std::nothrow) Work();
  if (!wk) { finish(FAILED, W_NO_HEAP); return false; }
  if (op != OP_UNCOMPRESS) {
    wk->w = (LogPx1Writer*)malloc(logPx1WriterBytesFor(st.window, st.table));
    if (!wk->w) { finish(FAILED, W_NO_HEAP); return false; }
  }
  dropTmp();
  platformLog("[LOG] convert start: %u files, %lu B%s\n", (unsigned)st.filesTotal, (unsigned long)st.allIn,
              op == OP_UNCOMPRESS ? " to plain text" : " to PX1");
  return true;
}
static void cancel() { if (running()) finish(STOPPED, W_CANCEL); }
static void dismiss() { if (!running()) { st.phase = IDLE; menu_dirty = true; } }

static void outWrite(const uint8_t* p, size_t n) {
  if (!n) return;
  if (wk->out.write(p, n) != n) { finish(FAILED, W_WRITE); return; }
  st.fileOut += (uint32_t)n; flashguard::noteWritten((uint32_t)n);
}
static void hashText(const uint8_t* p, size_t n) {
  for (size_t i = 0; i < n; ++i) wk->hash = (wk->hash ^ p[i]) * 16777619UL;
  wk->text += (uint32_t)n;
}
// Text into the output: through the encoder (PX1) or straight (plain text).
static void emitText(const uint8_t* s, size_t n) {
  hashText(s, n);
  if (!wk->w) { outWrite(s, n); return; }
  while (n && running()) {
    const uint32_t k = wk->w->enc.append(s, (uint32_t)n);
    s += k; n -= k;
    if (!wk->w->enc.space()) { const uint32_t b = wk->w->enc.encodeBlock(wk->w->blk); outWrite(wk->w->blk, b); }
  }
}

static bool openNext() {
  uint32_t id = 0, size = 0;
  if (!scan(srcPx1(), st.lastId, &id, &size, nullptr, nullptr)) return false;
  st.fileId = id; st.lastId = id; st.fileIn = size; st.fileInPos = 0; st.fileOut = 0;
  char src[40], t[24]; path(src, sizeof src, id, srcPx1()); tmpPath(t, sizeof t);
  if (!wk->r.open(src) || wk->r.note) {                  // unreadable (e.g. an old version-1 .px1): leave it
    wk->r.close(); ++st.skipped; ++st.filesDone; st.allInDone += size;
    platformLog("[LOG] convert: %s skipped (cannot read it)\n", src);
    return true;
  }
  wk->out = LittleFS.open(t, "w");
  if (!wk->out) { finish(FAILED, W_WRITE); return true; }
  wk->text = 0; wk->hash = 2166136261UL;
  if (wk->w) {
    LogPx1Writer& w = *wk->w;
    w.window = LOG_PX1_WINDOWS[st.window]; w.table = st.table;
    w.enc.attach((uint8_t*)(&w + 1), w.window, LOG_PX1_TABLES[st.table].sets, LOG_PX1_TABLES[st.table].ways);
    w.enc.reset();
    px1::fileHeader(w.hdr, w.window);
    outWrite(w.hdr, sizeof w.hdr);
  }
  st.step = S_CONVERT;
  return true;
}
static uint32_t srcPos() {
  if (!wk->r.f) return st.fileIn;
  const uint32_t p = (uint32_t)wk->r.f.position();
  const uint32_t buffered = wk->r.d ? (uint32_t)(wk->r.in - wk->r.ipos) : 0U;
  return p > buffered ? p - buffered : 0U;
}

// Swap the checked temp file in for the original (or drop it when it is not smaller and the source was PX1).
static void commit() {
  char src[40], dst[40], t[24];
  path(src, sizeof src, st.fileId, srcPx1()); path(dst, sizeof dst, st.fileId, st.op != OP_UNCOMPRESS); tmpPath(t, sizeof t);
  const bool keepOld = st.op != OP_UNCOMPRESS && st.fileOut >= st.fileIn;   // PX1 that did not shrink: keep the original
  if (keepOld) { LittleFS.remove(t); ++st.kept; st.allOut += st.fileIn; }
  else if (!LittleFS.remove(src) || !LittleFS.rename(t, dst)) { finish(FAILED, W_WRITE); return; }
  else st.allOut += st.fileOut;
  platformLog("[LOG] convert: %s %lu B -> %s %lu B%s\n", src, (unsigned long)st.fileIn, keepOld ? src : dst,
              (unsigned long)(keepOld ? st.fileIn : st.fileOut), keepOld ? " (kept, not smaller)" : "");
  ++st.filesDone; st.allInDone += st.fileIn; st.fileInPos = st.fileIn;
  st.step = S_NEXT;
}

static void service() {
  if (!running() || !wk) return;
  const uint32_t t0 = platformMicros();
  uint16_t chunks = 0;
  while (running() && (uint32_t)(platformMicros() - t0) < STEP_US && chunks++ < STEP_CHUNKS) {
    if (st.step == S_NEXT) {
      if (!openNext()) { finish(DONE, W_NONE); return; }
      continue;
    }
    if (st.step == S_CONVERT) {
      if (flashguard::freeBytes() < MINESPCLONE_FLASH_LOG_RESERVE) { finish(FAILED, W_NO_FLASH); return; }
      size_t n = 0;
      if (!wk->r.d) { const int k = wk->r.f.read(wk->buf, sizeof wk->buf); n = k > 0 ? (size_t)k : 0; }   // plain text: raw reads
      else { int c; while (n < sizeof wk->buf && (c = wk->r.read()) >= 0) wk->buf[n++] = (uint8_t)c; }
      if (n) { emitText(wk->buf, n); if (!running()) return; st.fileInPos = srcPos(); continue; }
      if (wk->r.d && wk->r.d->error && !wk->r.d->badVersion) {   // a damaged .px1: keep it as it is
        wk->r.close(); wk->out.close(); dropTmp(); ++st.skipped; ++st.filesDone; st.allInDone += st.fileIn; st.step = S_NEXT;
        continue;
      }
      if (wk->w) { const uint32_t b = wk->w->enc.encodeBlock(wk->w->blk); outWrite(wk->w->blk, b); }
      if (!running()) return;
      wk->r.close(); wk->out.close(); st.fileInPos = st.fileIn;
      if (wk->w) {                                       // PX1 output: decode it back before the original goes
        char t[24]; tmpPath(t, sizeof t);
        if (!wk->r.open(t)) { finish(FAILED, W_VERIFY); return; }
        wk->vText = 0; wk->vHash = 2166136261UL;
        st.step = S_VERIFY;
      } else commit();
      continue;
    }
    // S_VERIFY
    int c, k = 0;
    while (k < 256 && (c = wk->r.read()) >= 0) { wk->vHash = (wk->vHash ^ (uint8_t)c) * 16777619UL; ++wk->vText; ++k; }
    if (k == 256) continue;
    const bool ok = !(wk->r.d && wk->r.d->error) && wk->vText == wk->text && wk->vHash == wk->hash;
    wk->r.close();
    if (!ok) { finish(FAILED, W_VERIFY); return; }
    commit();
  }
}

static void whyText(uint8_t why, char* out, size_t n) {
  switch (why) {
    case W_CANCEL: platformSnprintf(out, n, "cancelled"); break;
    case W_NO_FS: platformSnprintf(out, n, "no file system"); break;
    case W_NO_HEAP: platformSnprintf(out, n, "not enough heap"); break;
    case W_NO_FLASH: platformSnprintf(out, n, "flash under the log reserve"); break;
    case W_WRITE: platformSnprintf(out, n, "flash write failed"); break;
    case W_VERIFY: platformSnprintf(out, n, "check failed, original kept"); break;
    case W_NOTHING: platformSnprintf(out, n, "no matching logs"); break;
    default: if (n) out[0] = '\0'; break;
  }
}

}  // namespace logconv
