// device_files.h - /files: LittleFS browser (Stage 1, V63q) with file operations, PX1-compressed transfers and a
// live log view (Stage 2, V63bm; see the block above filesApiDownload). Included by server.h after adminAuth().
//
// Routes (all behind the admin login):
//   GET /files                      the page (PROGMEM)
//   GET /files/api/list?dir=&start= JSON listing, at most FILES_LIST_PAGE entries per response
//   GET /files/api/stat?path=       JSON {size, dir}
//   GET /files/api/read?path=&off=&len=   raw bytes (<= FILES_READ_MAX) for the hex viewer
//   GET /files/api/download?path=   the file, streamed from flash
// (Stage 1 text) Every handler refuses with 503 when free heap is low, so
// browsing can never starve the engine. Zipping, JSON bundling and R55 inspection are done by the
// browser, which keeps this module small.
#pragma once
#include "platform_flash.h"
#include "route_table.h"
#include "px1.h"
#include "flash_guard.h"
#include <memory>
#include <new>

static bool filesWorldRunning();
static const char* (*files_active_log)() = nullptr;   // set by device_ui.h: open session log path, "" when none
static constexpr unsigned FILES_LIST_PAGE = 32;    // entries per list response (bounds heap use)
static constexpr unsigned FILES_READ_MAX = 1024;   // bytes per read request
#if defined(ESP8266)
// Measured 2026-12-08: the menu idles at about 9.3-10 KB free and a request dips lower, so 9000 refused
// every call. The world pool keeps >= 8192 B free while playing; 5000 leaves room for one small response.
static constexpr uint32_t FILES_MIN_HEAP = 5000;
#else
static constexpr uint32_t FILES_MIN_HEAP = 9000;
#endif

// Only plain names: letters, digits, '.', '_', '-', ' ' and '/' separators; no "..", no "//".
static bool filesPathOk(const String& p) {
  if (!p.length() || p.length() > 63 || p[0] != '/') return false;
  for (unsigned i = 0; i < p.length(); ++i) {
    const char c = p[i];
    const bool ok = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                    c == '/' || c == '.' || c == '_' || c == '-' || c == ' ';
    if (!ok) return false;
    if (i + 1 < p.length()) {
      if (c == '.' && p[i + 1] == '.') return false;
      if (c == '/' && p[i + 1] == '/') return false;
    }
  }
  return true;
}

static bool filesParam(AsyncWebServerRequest* r, const char* key, String& out) {
  if (!r->hasParam(key)) return false;
  out = r->getParam(key)->value();
  return true;
}
static unsigned long filesNumParam(AsyncWebServerRequest* r, const char* key, unsigned long def, unsigned long maxv) {
  if (!r->hasParam(key)) return def;
  const String v = r->getParam(key)->value();
  if (!v.length() || v.length() > 10) return def;
  unsigned long n = 0;
  for (unsigned i = 0; i < v.length(); ++i) {
    if (v[i] < '0' || v[i] > '9') return def;
    n = n * 10UL + (unsigned long)(v[i] - '0');
  }
  return n > maxv ? maxv : n;
}

// Common gate: auth, heap, and a validated path parameter. Returns false after replying.
static bool filesGate(AsyncWebServerRequest* r, const char* key, String& path) {
  if (!adminAuth(r)) return false;
  const uint32_t freeHeap = (uint32_t)ESP.getFreeHeap();
  if (freeHeap < FILES_MIN_HEAP) {
    char msg[64];
    platformSnprintf(msg, sizeof msg, "Low heap (%lu B free, need %lu); retry", (unsigned long)freeHeap, (unsigned long)FILES_MIN_HEAP);
    r->send(503, "text/plain", msg);
    return false;
  }
  if (!filesParam(r, key, path)) path = "/";
  if (path.length() > 1 && path.endsWith("/")) path.remove(path.length() - 1);
  if (!filesPathOk(path)) { r->send_P(400, "text/plain", platformFlashP("Invalid path")); return false; }
  return true;
}

static void filesJsonName(AsyncResponseStream* s, const char* name) {
  const char* slash = strrchr(name, '/');  // some cores return the full path
  if (slash) name = slash + 1;
  char buf[48];
  unsigned n = 0;
  for (; *name && n + 2 < sizeof(buf); ++name) {
    const char c = *name;
    if (c == '"' || c == '\\') buf[n++] = '\\';
    buf[n++] = (c < 0x20) ? '?' : c;
  }
  buf[n] = 0;
  s->print(buf);
}

static void filesApiList(AsyncWebServerRequest* r) {
  String dir;
  if (!filesGate(r, "dir", dir)) return;
  const unsigned start = (unsigned)filesNumParam(r, "start", 0, 4096);

#if defined(ESP32)
  File d = LittleFS.open(dir);
  if (!d || !d.isDirectory()) { if (d) d.close(); r->send_P(404, "text/plain", platformFlashP("No such directory")); return; }
#else
  if (dir != "/" && !LittleFS.exists(dir)) { r->send_P(404, "text/plain", platformFlashP("No such directory")); return; }
  Dir d = LittleFS.openDir(dir);
#endif

  size_t total = 0, used = 0;
#if defined(ESP32)
  total = LittleFS.totalBytes(); used = LittleFS.usedBytes();
#else
  FSInfo fi;
  if (LittleFS.info(fi)) { total = fi.totalBytes; used = fi.usedBytes; }
#endif

  AsyncResponseStream* s = r->beginResponseStream("application/json");
  s->addHeader("Cache-Control", "no-store");
  {
    const char* lg = files_active_log ? files_active_log() : "";
    platformStreamPrintf(s, "{\"total\":%lu,\"used\":%lu,\"heap\":%lu,\"running\":%u,\"log\":\"%s\",\"start\":%u,\"items\":[",
              (unsigned long)total, (unsigned long)used, (unsigned long)ESP.getFreeHeap(),
              (unsigned)(filesWorldRunning() ? 1U : 0U), lg ? lg : "", start);
  }

  unsigned index = 0, emitted = 0;
  bool more = false;
  auto emit = [&](const char* name, unsigned long size, bool isDir) {
    if (index++ < start) return true;
    if (emitted >= FILES_LIST_PAGE) { more = true; return false; }
    if (emitted++) s->print(platformFlash(","));
    s->print(platformFlash("{\"n\":\""));
    filesJsonName(s, name);
    platformStreamPrintf(s, "\",\"s\":%lu,\"d\":%u}", size, isDir ? 1U : 0U);
    return true;
  };
#if defined(ESP32)
  for (File f = d.openNextFile(); f; f = d.openNextFile()) {
    const String nm = f.name();
    const unsigned long sz = (unsigned long)f.size();
    const bool isDir = f.isDirectory();
    f.close();
    if (!emit(nm.c_str(), sz, isDir)) break;
  }
  d.close();
#else
  while (d.next()) {
    const String nm = d.fileName();
    if (!emit(nm.c_str(), (unsigned long)d.fileSize(), d.isDirectory())) break;
  }
#endif
  platformStreamPrintf(s, "],\"more\":%u}", more ? 1U : 0U);
  r->send(s);
}

static void filesApiStat(AsyncWebServerRequest* r) {
  String path;
  if (!filesGate(r, "path", path)) return;
  File f = LittleFS.open(path, "r");
  if (!f) { r->send_P(404, "text/plain", platformFlashP("Not found")); return; }
  const unsigned long size = (unsigned long)f.size();
  const bool isDir = f.isDirectory();
  f.close();
  char b[64];
  platformSnprintf(b, sizeof(b), "{\"size\":%lu,\"dir\":%u}", size, isDir ? 1U : 0U);
  auto* resp = r->beginResponse(200, "application/json", b);
  resp->addHeader("Cache-Control", "no-store");
  r->send(resp);
}

static void filesApiRead(AsyncWebServerRequest* r) {
  String path;
  if (!filesGate(r, "path", path)) return;
  unsigned long off = filesNumParam(r, "off", 0, 0x7fffffffUL);
  unsigned long len = filesNumParam(r, "len", 256, FILES_READ_MAX);
  File f = LittleFS.open(path, "r");
  if (!f || f.isDirectory()) { if (f) f.close(); r->send_P(404, "text/plain", platformFlashP("Not a file")); return; }
  const unsigned long size = (unsigned long)f.size();
  if (off > size) off = size;
  if (len > size - off) len = size - off;
  AsyncResponseStream* s = r->beginResponseStream("application/octet-stream");
  s->addHeader("Cache-Control", "no-store");
  s->addHeader("X-File-Size", String(size));
  if (len && f.seek((uint32_t)off)) {
    uint8_t buf[128];  // small stack buffer; the response stream holds the copy
    while (len) {
      const size_t want = len < sizeof(buf) ? (size_t)len : sizeof(buf);
      const int n = f.read(buf, want);
      if (n <= 0) break;
      s->write(buf, (size_t)n);
      len -= (unsigned long)n;
    }
  }
  f.close();
  r->send(s);
}

// ===================================================================================================== V63bm
// Stage 2: file operations, PX1-compressed transfers, live log view.
//   POST /files/api/op?op=delete|mkdir|move|copy&path=&to=   queue one operation (202); refused while a world runs
//   GET  /files/api/opstatus                                  {"state":0 idle|1 queued|2 running|3 done,"seq","ok","msg"}
//   POST /files/api/upload?path=&size=[&overwrite=1]          body = PX1 stream (see px1.h); decoded while it arrives
//   POST /files/api/logflush                                  ask the main loop to flush the open session log now
//   GET  /files/api/download?path=[&off=][&px1=0]             PX1 stream of the file from off (X-PX1: 1), or raw
// Everything that writes is refused while a world is running ("read-only during gameplay"). Operations run in the
// main loop (filesServiceOps), never in the web callback, so a long copy cannot stall the network task.
// Uploads write from the web callback, one at a time, into /.upload.part, renamed onto the target at the end.

static bool filesWorldRunning() { return app_state == STATE_PLAYING; }
static volatile bool files_log_flush_req = false;
static bool filesIsActiveLogUnder(const String& p) {
  const char* a = files_active_log ? files_active_log() : nullptr;
  if (!a || !*a) return false;
  const size_t n = p.length();
  if (p == "/") return true;
  return strncmp(a, p.c_str(), n) == 0 && (a[n] == 0 || a[n] == '/');
}
static bool filesIsDir(const String& p) {
  if (p == "/") return true;
  File f = LittleFS.open(p, "r");
  const bool d = f && f.isDirectory();
  if (f) f.close();
  return d;
}
static String filesParent(const String& p) { const int s = p.lastIndexOf('/'); return s <= 0 ? String("/") : p.substring(0, s); }

// ---- operation queue (one slot) -------------------------------------------------------------------------------
enum : uint8_t { FOP_IDLE = 0, FOP_QUEUED = 1, FOP_RUNNING = 2, FOP_DONE = 3 };
enum : uint8_t { FOP_DELETE = 1, FOP_MKDIR, FOP_MOVE, FOP_COPY };
struct FilesOp { volatile uint8_t state; uint8_t kind; bool ok; uint32_t seq; char a[64], b[64], msg[96]; };
static FilesOp files_op = {};

// Size of a file or a whole tree (for the free-space check before copying).
static uint32_t filesTreeSize(const String& p, uint8_t depth = 0) {
  if (depth > 8) return 0;
  if (!filesIsDir(p)) { File f = LittleFS.open(p, "r"); const uint32_t s = f ? (uint32_t)f.size() : 0; if (f) f.close(); return s; }
  uint32_t total = 0;
#if defined(ESP32)
  File d = LittleFS.open(p);
  for (File f = d.openNextFile(); f; f = d.openNextFile()) {
    String nm = f.name(); const int sl = nm.lastIndexOf('/'); if (sl >= 0) nm = nm.substring(sl + 1);
    const bool dir = f.isDirectory(); const uint32_t s = (uint32_t)f.size(); f.close();
    total += dir ? filesTreeSize(p == "/" ? "/" + nm : p + "/" + nm, depth + 1) : s;
  }
  d.close();
#else
  Dir d = LittleFS.openDir(p);
  while (d.next()) total += d.isDirectory() ? filesTreeSize(p == "/" ? "/" + d.fileName() : p + "/" + d.fileName(), depth + 1) : (uint32_t)d.fileSize();
#endif
  return total;
}
// First entry of a directory (name only); false when empty.
static bool filesFirstChild(const String& dir, String& name) {
#if defined(ESP32)
  File d = LittleFS.open(dir);
  if (!d) return false;
  File f = d.openNextFile();
  const bool any = (bool)f;
  if (any) { name = f.name(); const int sl = name.lastIndexOf('/'); if (sl >= 0) name = name.substring(sl + 1); f.close(); }
  d.close();
  return any;
#else
  Dir d = LittleFS.openDir(dir);
  if (!d.next()) return false;
  name = d.fileName();
  return true;
#endif
}
static bool filesRemoveTree(const String& p, uint8_t depth = 0) {
  if (depth > 8) return false;
  if (!filesIsDir(p)) return LittleFS.remove(p);
  String child;
  for (unsigned guard = 0; guard < 4096 && filesFirstChild(p, child); ++guard) {
    if (!filesRemoveTree(p + "/" + child, depth + 1)) return false;
    platformYield();
  }
  return !LittleFS.exists(p) || LittleFS.rmdir(p);   // ESP8266 LittleFS may drop empty directories by itself
}
static bool filesCopyFile(const String& from, const String& to) {
  File in = LittleFS.open(from, "r");
  if (!in) return false;
  File out = LittleFS.open(to, "w");
  if (!out) { in.close(); return false; }
  uint8_t buf[256];
  bool ok = true;
  for (;;) {
    const int n = in.read(buf, sizeof buf);
    if (n <= 0) break;
    if (out.write(buf, (size_t)n) != (size_t)n) { ok = false; break; }
    flashguard::noteWritten((uint32_t)n);
    platformYield();
  }
  const bool sizes = ok && out.size() == in.size();
  out.close(); in.close();
  if (!sizes) LittleFS.remove(to);
  return sizes;
}
static bool filesCopyTree(const String& from, const String& to, uint8_t depth = 0) {
  if (depth > 8) return false;
  if (!filesIsDir(from)) return filesCopyFile(from, to);
  if (!LittleFS.mkdir(to)) return false;
  // Collect names first: creating files while a directory iterator is open is not portable.
  String names[32]; unsigned n = 0, start = 0;
  for (;;) {
    n = 0; unsigned idx = 0;
#if defined(ESP32)
    File d = LittleFS.open(from);
    for (File f = d.openNextFile(); f; f = d.openNextFile()) {
      if (idx++ >= start && n < 32) { String nm = f.name(); const int sl = nm.lastIndexOf('/'); names[n++] = sl >= 0 ? nm.substring(sl + 1) : nm; }
      f.close();
    }
    d.close();
#else
    Dir d = LittleFS.openDir(from);
    while (d.next()) if (idx++ >= start && n < 32) names[n++] = d.fileName();
#endif
    for (unsigned i = 0; i < n; ++i) if (!filesCopyTree(from + "/" + names[i], to + "/" + names[i], depth + 1)) return false;
    if (n < 32) return true;
    start += n;
  }
}
// Main loop: run the queued operation.
static void filesServiceOps() {
  if (files_op.state != FOP_QUEUED) return;
  files_op.state = FOP_RUNNING;
  const String a = files_op.a, b = files_op.b;
  bool ok = false;
  const char* what = platformFlashP("");   // V63du: flash strings, copied once below
  if (filesWorldRunning()) { what = platformFlashP("a world started; nothing changed"); }
  else {
#if MINESPCLONE_R55_RETAIN_WRITES
    regionstore::invalidateCache();
#endif
    switch (files_op.kind) {
    case FOP_DELETE: ok = filesRemoveTree(a); what = ok ? platformFlashP("deleted") : platformFlashP("delete failed (partly removed?)"); break;
    case FOP_MKDIR: ok = LittleFS.mkdir(a); what = ok ? platformFlashP("folder created") : platformFlashP("mkdir failed"); break;
    case FOP_MOVE: ok = LittleFS.rename(a, b); what = ok ? platformFlashP("moved") : platformFlashP("move failed"); break;
    case FOP_COPY: {
      flashguard::probe();
      const uint32_t need = filesTreeSize(a);
      if (flashguard::freeBytes() < need + MINESPCLONE_FLASH_LOG_RESERVE) { what = platformFlashP("not enough free flash (keeps the 128 KB reserve)"); break; }
      ok = filesCopyTree(a, b);
      if (!ok) filesRemoveTree(b);
      what = ok ? platformFlashP("copied") : platformFlashP("copy failed; partial copy removed");
      break;
    }
  }
  }
  flashguard::probe();
  files_op.ok = ok;
  char wb[56]; platformFlashCopy(wb, sizeof wb, what);
  platformSnprintf(files_op.msg, sizeof files_op.msg, "%s: %s", a.c_str(), wb);
  platformLog("[FILES] op %u %s -> %s: %s\n", (unsigned)files_op.kind, a.c_str(), b.c_str(), wb);
  files_op.state = FOP_DONE;
}
static void filesReplyJson(AsyncWebServerRequest* r, int code, const char* json) {
  auto* resp = r->beginResponse(code, "application/json", json);
  resp->addHeader("Cache-Control", "no-store");
  r->send(resp);
}
static void filesApiOp(AsyncWebServerRequest* r) {
  String path;
  if (!filesGate(r, "path", path)) return;
  if (filesWorldRunning()) { r->send_P(423, "text/plain", platformFlashP("A world is running: files are read-only. Stop it in /admin first.")); return; }
  if (files_op.state == FOP_QUEUED || files_op.state == FOP_RUNNING) { r->send_P(409, "text/plain", platformFlashP("Another operation is running; retry")); return; }
  String op, to;
  filesParam(r, "op", op);
  uint8_t kind = op == "delete" ? FOP_DELETE : op == "mkdir" ? FOP_MKDIR : op == "move" ? FOP_MOVE : op == "copy" ? FOP_COPY : 0;
  if (!kind) { r->send_P(400, "text/plain", platformFlashP("Unknown op")); return; }
  const bool exists = path == "/" || LittleFS.exists(path);
  if (kind == FOP_MKDIR) {
    if (exists) { r->send_P(409, "text/plain", platformFlashP("Already exists")); return; }
    if (!filesIsDir(filesParent(path))) { r->send_P(404, "text/plain", platformFlashP("Parent folder missing")); return; }
  } else {
    if (path == "/") { r->send_P(400, "text/plain", platformFlashP("Not on /")); return; }
    if (!exists) { r->send_P(404, "text/plain", platformFlashP("Not found")); return; }
    if (kind != FOP_COPY && filesIsActiveLogUnder(path)) { r->send_P(423, "text/plain", platformFlashP("That is (or holds) the session log being recorded")); return; }
  }
  if (kind == FOP_MOVE || kind == FOP_COPY) {
    if (!filesParam(r, "to", to)) { r->send_P(400, "text/plain", platformFlashP("Missing to")); return; }
    if (to.length() > 1 && to.endsWith("/")) to.remove(to.length() - 1);
    if (!filesPathOk(to) || to == "/") { r->send_P(400, "text/plain", platformFlashP("Invalid to")); return; }
    if (LittleFS.exists(to)) { r->send_P(409, "text/plain", platformFlashP("Target exists")); return; }
    if (!filesIsDir(filesParent(to))) { r->send_P(404, "text/plain", platformFlashP("Target folder missing")); return; }
    if (to.length() > path.length() && strncmp(to.c_str(), path.c_str(), path.length()) == 0 && to[path.length()] == '/') {
      r->send_P(400, "text/plain", platformFlashP("Cannot put a folder inside itself")); return;
    }
  }
  files_op.kind = kind; files_op.ok = false; files_op.msg[0] = 0;
  platformSnprintf(files_op.a, sizeof files_op.a, "%s", path.c_str());
  platformSnprintf(files_op.b, sizeof files_op.b, "%s", to.c_str());
  ++files_op.seq;
  files_op.state = FOP_QUEUED;
  char b[40]; platformSnprintf(b, sizeof b, "{\"seq\":%lu}", (unsigned long)files_op.seq);
  filesReplyJson(r, 202, b);
}
static void filesApiOpStatus(AsyncWebServerRequest* r) {
  if (!adminAuth(r)) return;
  char b[200], m[100]; unsigned n = 0;
  for (const char* s = files_op.msg; *s && n + 2 < sizeof m; ++s) { if (*s == '"' || *s == '\\') m[n++] = '\\'; m[n++] = *s < 0x20 ? '?' : *s; }
  m[n] = 0;
  platformSnprintf(b, sizeof b, "{\"state\":%u,\"seq\":%lu,\"ok\":%u,\"msg\":\"%s\"}", (unsigned)files_op.state,
                   (unsigned long)files_op.seq, files_op.ok ? 1U : 0U, m);
  filesReplyJson(r, 200, b);
}
static void filesApiLogFlush(AsyncWebServerRequest* r) {
  if (!adminAuth(r)) return;
  files_log_flush_req = true;
  r->send(204);
}

// ---- PX1 download ---------------------------------------------------------------------------------------------
struct FilesPx1Download {
  File f;
  px1::Encoder enc;
  uint8_t blk[px1::MAX_BLOCK_BYTES];
  uint16_t blkLen = 0, blkPos = 0;
  uint8_t magicPos = 0;
  bool eof = false;
  uint32_t rawSent = 0;
  // Fill up to maxLen bytes of the PX1 stream; 0 = finished.
  size_t fill(uint8_t* out, size_t maxLen) {
    size_t n = 0;
    while (n < maxLen) {
      if (magicPos < sizeof(px1::FILE_MAGIC)) { out[n++] = px1::FILE_MAGIC[magicPos++]; continue; }
      if (blkPos < blkLen) {
        size_t k = blkLen - blkPos; if (k > maxLen - n) k = maxLen - n;
        memcpy(out + n, blk + blkPos, k); n += k; blkPos = (uint16_t)(blkPos + k); continue;
      }
      // Next block: read a full 256 B chunk (or what is left) straight into the encoder's input.
      while (!eof && enc.space()) {
        const int got = f.read(enc.buf + enc.hist + enc.pend, enc.space());
        if (got <= 0) { eof = true; break; }
        enc.pend = (uint16_t)(enc.pend + got);
      }
      if (!enc.pend) break;                       // end of file and nothing pending: stream complete
      rawSent += enc.pend;
      blkLen = (uint16_t)enc.encodeBlock(blk); blkPos = 0;
    }
    return n;
  }
};

// ---- bundle: many small files of one folder in ONE PX1 stream ------------------------------------------------
// GET /files/api/bundle?dir=&start=0[&small=16384][&max=64][&limit=131072]
// One request instead of one per file (each request costs a TCP/HTTP round trip on the ESP), and the files share
// one PX1 window, so small similar files compress better together. Decoded content = records:
//   'F' u8 nameLen, name, u32 LE size, data[size]      a regular file of the folder (size <= small)
//   'E' u32 LE next                                     end of this bundle; next = entry index to resume from
//                                                       with start=next, 0xFFFFFFFF = folder finished
// Entries are taken in directory order from index `start`; sub-folders and files larger than `small` are skipped
// (the page fetches those one by one). A bundle stops after `max` files or `limit` raw bytes.
struct FilesDirIter {
#if defined(ESP32)
  File d;
  bool open(const String& p) { d = LittleFS.open(p); return d && d.isDirectory(); }
  bool next(String& name, bool& dir, uint32_t& size) {
    File f = d.openNextFile(); if (!f) return false;
    name = f.name(); const int sl = name.lastIndexOf('/'); if (sl >= 0) name = name.substring(sl + 1);
    dir = f.isDirectory(); size = dir ? 0 : (uint32_t)f.size(); f.close(); return true;
  }
#else
  Dir d;
  bool open(const String& p) { if (p != "/" && !LittleFS.exists(p)) return false; d = LittleFS.openDir(p); return true; }
  bool next(String& name, bool& dir, uint32_t& size) {
    if (!d.next()) return false;
    name = d.fileName(); dir = d.isDirectory(); size = dir ? 0 : (uint32_t)d.fileSize(); return true;
  }
#endif
};
struct FilesBundle {
  px1::Encoder enc;
  uint8_t blk[px1::MAX_BLOCK_BYTES];
  uint16_t blkLen = 0, blkPos = 0;
  uint8_t magicPos = 0;
  FilesDirIter it;
  String dir;
  uint32_t idx = 0, start = 0, small = 16384, maxFiles = 64, limit = 131072, files = 0, raw = 0;
  File cur; uint32_t curLeft = 0;
  uint8_t hdr[2 + 64 + 4]; uint8_t hdrLen = 0, hdrPos = 0;
  bool ended = false;          // the 'E' record has been queued
  void endRecord(uint32_t next) {
    hdr[0] = 'E'; for (int k = 0; k < 4; ++k) hdr[1 + k] = (uint8_t)(next >> (8 * k));
    hdrLen = 5; hdrPos = 0; ended = true;
  }
  // Queue the next record header (or the end record). False when nothing more will come.
  bool advance() {
    if (ended) return false;
    if (files >= maxFiles || raw >= limit) { endRecord(idx); return true; }
    String name; bool isDir = false; uint32_t size = 0;
    while (it.next(name, isDir, size)) {
      const uint32_t at = idx++;
      if (at < start || isDir || size > small || name.length() > 64 || name.length() == 0) continue;
      const String path = dir == "/" ? "/" + name : dir + "/" + name;
      cur = LittleFS.open(path, "r");
      if (!cur) continue;
      hdr[0] = 'F'; hdr[1] = (uint8_t)name.length();
      memcpy(hdr + 2, name.c_str(), name.length());
      for (int k = 0; k < 4; ++k) hdr[2 + name.length() + k] = (uint8_t)(size >> (8 * k));
      hdrLen = (uint8_t)(2 + name.length() + 4); hdrPos = 0;
      curLeft = size; ++files; raw += size;
      return true;
    }
    endRecord(0xFFFFFFFFUL);
    return true;
  }
  // Raw archive bytes for the encoder; 0 = archive complete.
  uint32_t produce(uint8_t* dst, uint32_t n) {
    uint32_t got = 0;
    while (got < n) {
      if (hdrPos < hdrLen) { const uint32_t k = hdrLen - hdrPos < n - got ? hdrLen - hdrPos : n - got; memcpy(dst + got, hdr + hdrPos, k); hdrPos = (uint8_t)(hdrPos + k); got += k; continue; }
      if (curLeft) {
        uint32_t want = curLeft < n - got ? curLeft : n - got;
        int r = cur.read(dst + got, want);
        if (r <= 0) { memset(dst + got, 0, want); r = (int)want; }   // file shrank meanwhile: keep the framing
        got += (uint32_t)r; curLeft -= (uint32_t)r;
        if (!curLeft) cur.close();
        continue;
      }
      if (!advance()) break;
    }
    return got;
  }
  size_t fill(uint8_t* out, size_t maxLen) {
    size_t n = 0;
    while (n < maxLen) {
      if (magicPos < sizeof(px1::FILE_MAGIC)) { out[n++] = px1::FILE_MAGIC[magicPos++]; continue; }
      if (blkPos < blkLen) {
        size_t k = blkLen - blkPos; if (k > maxLen - n) k = maxLen - n;
        memcpy(out + n, blk + blkPos, k); n += k; blkPos = (uint16_t)(blkPos + k); continue;
      }
      const uint32_t got = produce(enc.buf + enc.hist + enc.pend, enc.space());
      enc.pend = (uint16_t)(enc.pend + got);
      if (!enc.pend) break;
      blkLen = (uint16_t)enc.encodeBlock(blk); blkPos = 0;
    }
    return n;
  }
};
static void filesApiBundle(AsyncWebServerRequest* r) {
  String dir;
  if (!filesGate(r, "dir", dir)) return;
  if ((uint32_t)ESP.getFreeHeap() < sizeof(FilesBundle) + FILES_MIN_HEAP) { r->send_P(503, "text/plain", platformFlashP("Low heap for a bundle; fetch files one by one")); return; }
  FilesBundle* b = new (std::nothrow) FilesBundle();
  if (!b) { r->send_P(503, "text/plain", platformFlashP("Low heap for a bundle; fetch files one by one")); return; }
  std::shared_ptr<FilesBundle> sp(b);
  if (!b->it.open(dir)) { r->send_P(404, "text/plain", platformFlashP("No such directory")); return; }
  b->dir = dir;
  b->enc.reset();
  b->start = (uint32_t)filesNumParam(r, "start", 0, 100000);
  b->small = (uint32_t)filesNumParam(r, "small", 16384, 1UL << 20);
  b->maxFiles = (uint32_t)filesNumParam(r, "max", 64, 256);
  b->limit = (uint32_t)filesNumParam(r, "limit", 131072, 1UL << 20);
  auto* resp = r->beginChunkedResponse("application/octet-stream", [sp](uint8_t* o, size_t m, size_t) -> size_t { return sp->fill(o, m); });
  resp->addHeader("Cache-Control", "no-store");
  resp->addHeader("X-PX1", "1");
  r->send(resp);
}

// ---- PX1 upload -----------------------------------------------------------------------------------------------
static constexpr uint32_t FILES_UPLOAD_MAX_PAYLOAD = 600;   // the page's encoder writes 256 B chunks (<= 263 B)
static const char FILES_UPLOAD_TMP[] = "/.upload.part";
struct FilesUpload {
  px1::Decoder dec;
  uint8_t blk[px1::BLOCK_HEADER + FILES_UPLOAD_MAX_PAYLOAD];
  uint16_t have = 0, need = px1::BLOCK_HEADER;   // bytes of the current block buffered / needed
  uint16_t rp = 0;                               // decoder read position in blk
  uint8_t magic[6]; uint8_t magicHave = 0, mi = 0;
  File out;
  uint32_t expect = 0, written = 0;
  bool failed = false, started = false;
  char err[64] = "";
  uint16_t errCode = 400;   // V63du: 423 only for "world running" (was any message starting with 'A')
  String target;
  bool overwrite = false;
  static int rd(void* c) { FilesUpload& u = *(FilesUpload*)c; if (u.mi < 6) return u.mi < u.magicHave ? u.magic[u.mi++] : -1; return u.rp < u.have ? u.blk[u.rp++] : -1; }
  // V63du: e is a flash string (platformFlashP), so the messages stay out of DRAM.
  void fail(const char* e, uint16_t code = 400) { if (!failed) { failed = true; errCode = code; platformFlashCopy(err, sizeof err, e); } }
};
static FilesUpload* files_upload = nullptr;
static uint32_t files_upload_last_ms = 0;
static void filesUploadDrop() {
  if (!files_upload) return;
  if (files_upload->out) files_upload->out.close();
  LittleFS.remove(FILES_UPLOAD_TMP);
  delete files_upload; files_upload = nullptr;
}
static void filesUploadBlock(FilesUpload& u) {
  // One complete block is in u.blk: decode its raw bytes and append them.
  u.rp = 0;
  u.dec.blockBytes = 0;                 // padding of the previous block lived in the previous buffer
  uint8_t outb[64]; unsigned on = 0;
  const uint32_t h = ((uint32_t)u.blk[0] << 16) | ((uint32_t)u.blk[1] << 8) | u.blk[2];
  const uint32_t raw = ((h >> 11) & 0x1FF) + 1;
  for (uint32_t i = 0; i < raw; ++i) {
    const int c = u.dec.get();
    if (c < 0) { u.fail(platformFlashP("PX1 decode error")); return; }
    outb[on++] = (uint8_t)c;
    if (on == sizeof outb || i + 1 == raw) {
      if (u.out.write(outb, on) != on) { u.fail(platformFlashP("flash write failed (full?)")); return; }
      u.written += on; flashguard::noteWritten(on); on = 0;
    }
  }
  if (u.written > u.expect) u.fail(platformFlashP("more data than the announced size"));
}
static void filesUploadBody(AsyncWebServerRequest* r, uint8_t* data, size_t len, size_t index, size_t total) {
  if (index == 0) {
    if (files_upload && (uint32_t)(millis() - files_upload_last_ms) < 15000UL) return;   // another upload is live
    filesUploadDrop();
    files_upload = new (std::nothrow) FilesUpload();
    if (!files_upload) return;                                   // reported by the request handler
    FilesUpload& u = *files_upload;
    String path;
    if (!adminAuth(r)) { u.fail(platformFlashP("auth")); }
    else if (filesWorldRunning()) u.fail(platformFlashP("A world is running: files are read-only"), 423);
    else if (!filesParam(r, "path", path) || !filesPathOk(path) || path == "/" || path == FILES_UPLOAD_TMP) u.fail(platformFlashP("Invalid path"));
    else if (filesIsActiveLogUnder(path)) u.fail(platformFlashP("That is the session log being recorded"));
    else if (filesIsDir(path)) u.fail(platformFlashP("A folder has that name"));
    else if (!filesIsDir(filesParent(path))) u.fail(platformFlashP("Target folder missing"));
    else {
      u.target = path;
      u.expect = (uint32_t)filesNumParam(r, "size", 0, 0x7fffffffUL);
      u.overwrite = r->hasParam("overwrite");
      if (LittleFS.exists(path) && !u.overwrite) u.fail(platformFlashP("Target exists (tick overwrite)"));
      flashguard::probe();
      if (!u.failed && flashguard::freeBytes() < u.expect + MINESPCLONE_FLASH_LOG_RESERVE) u.fail(platformFlashP("Not enough free flash (keeps the 128 KB reserve)"));
      if (!u.failed) { u.out = LittleFS.open(FILES_UPLOAD_TMP, "w"); if (!u.out) u.fail(platformFlashP("cannot create temp file")); }
    }
    u.started = true;
  }
  files_upload_last_ms = millis();
  if (!files_upload || files_upload->failed) return;
  FilesUpload& u = *files_upload;
  for (size_t i = 0; i < len && !u.failed; ++i) {
    const uint8_t c = data[i];
    if (u.magicHave < 6) {
      u.magic[u.magicHave++] = c;
      if (u.magicHave == 6) {
        if (memcmp(u.magic, px1::FILE_MAGIC, 6) != 0) { u.fail(platformFlashP("not a PX1 stream")); break; }
        u.dec.begin(FilesUpload::rd, &u);          // reads the 6 magic bytes back through rd()
        if (u.dec.error) u.fail(platformFlashP("bad PX1 header"));
      }
      continue;
    }
    u.blk[u.have++] = c;
    if (u.have == px1::BLOCK_HEADER) {
      const uint32_t h = ((uint32_t)u.blk[0] << 16) | ((uint32_t)u.blk[1] << 8) | u.blk[2];
      if ((h >> 20) != 0xA || (h & 0x7FF) > FILES_UPLOAD_MAX_PAYLOAD) { u.fail(platformFlashP("bad PX1 block")); break; }
      u.need = (uint16_t)(px1::BLOCK_HEADER + (h & 0x7FF));
    }
    if (u.have >= px1::BLOCK_HEADER && u.have == u.need) { filesUploadBlock(u); u.have = 0; u.need = px1::BLOCK_HEADER; }
  }
  (void)total;
}
// Called after the body: finish, rename, reply.
static void filesApiUpload(AsyncWebServerRequest* r) {
  if (!adminAuth(r)) return;
  if (!files_upload) { r->send_P(503, "text/plain", platformFlashP("No upload state (low heap or another upload running)")); return; }
  FilesUpload& u = *files_upload;
  if (!u.failed && (u.have || u.magicHave < 6)) u.fail(platformFlashP("stream ended mid-block"));
  if (!u.failed && u.written != u.expect) u.fail(platformFlashP("size mismatch after decoding"));
  if (u.out) u.out.close();
  if (!u.failed) {
#if MINESPCLONE_R55_RETAIN_WRITES
    regionstore::invalidateCache();
#endif
    if (LittleFS.exists(u.target) && !LittleFS.remove(u.target)) u.fail(platformFlashP("cannot replace the old file"));
    else if (!LittleFS.rename(FILES_UPLOAD_TMP, u.target)) u.fail(platformFlashP("rename failed"));
  }
  char b[128];
  if (u.failed) {
    platformSnprintf(b, sizeof b, "Upload failed: %s", u.err);
    LittleFS.remove(FILES_UPLOAD_TMP);
    r->send(u.errCode, "text/plain", b);
  } else {
    platformSnprintf(b, sizeof b, "{\"ok\":1,\"size\":%lu}", (unsigned long)u.written);
    platformLog("[FILES] uploaded %s (%lu B, PX1 in flight)\n", u.target.c_str(), (unsigned long)u.written);
    filesReplyJson(r, 200, b);
  }
  flashguard::probe();
  delete files_upload; files_upload = nullptr;
}

static void filesApiDownload(AsyncWebServerRequest* r) {
  String path;
  if (!filesGate(r, "path", path)) return;
  File f = LittleFS.open(path, "r");
  const bool bad = !f || f.isDirectory();
  const unsigned long size = bad ? 0 : (unsigned long)f.size();
  if (f) f.close();
  if (bad) { r->send_P(404, "text/plain", platformFlashP("Not a file")); return; }
  unsigned long off = filesNumParam(r, "off", 0, 0x7fffffffUL);
  if (off > size) off = size;
  // V63bm: file contents travel as a PX1 stream (the page decodes it). .px1 logs are already PX1 and go as they
  // are. If the encoder (~2.7 KB) does not fit in the heap, the raw file is sent and X-PX1 says so.
  String px; filesParam(r, "px1", px);
  const bool wantPx1 = !path.endsWith(".px1") && px != "0";
  if (wantPx1 && (uint32_t)ESP.getFreeHeap() >= sizeof(FilesPx1Download) + FILES_MIN_HEAP) {
    FilesPx1Download* st = new (std::nothrow) FilesPx1Download();
    if (st) {
      st->f = LittleFS.open(path, "r");
      st->enc.reset();
      if (st->f && (!off || st->f.seek((uint32_t)off))) {
        std::shared_ptr<FilesPx1Download> sp(st);
        auto* resp = r->beginChunkedResponse("application/octet-stream", [sp](uint8_t* b, size_t m, size_t) -> size_t { return sp->fill(b, m); });
        resp->addHeader("Cache-Control", "no-store");
        resp->addHeader("X-PX1", "1");
        resp->addHeader("X-File-Size", String(size));
        resp->addHeader("X-Offset", String(off));
        r->send(resp);
        return;
      }
      delete st;
    }
  }
  if (!off) {
    auto* resp = r->beginResponse(LittleFS, path, "application/octet-stream", true);
    resp->addHeader("Cache-Control", "no-store");
    resp->addHeader("X-PX1", "0");
    resp->addHeader("X-File-Size", String(size));
    r->send(resp);
    return;
  }
  // Raw tail from an offset (live view of a .px1 log, or the low-heap fallback).
  struct Tail { File f; };
  std::shared_ptr<Tail> t(new (std::nothrow) Tail());
  if (!t) { r->send_P(503, "text/plain", platformFlashP("Low heap; retry")); return; }
  t->f = LittleFS.open(path, "r");
  if (!t->f || !t->f.seek((uint32_t)off)) { r->send_P(404, "text/plain", platformFlashP("Not a file")); return; }
  auto* resp = r->beginChunkedResponse("application/octet-stream", [t](uint8_t* b, size_t m, size_t) -> size_t {
    const int n = t->f.read(b, m); return n > 0 ? (size_t)n : 0; });
  resp->addHeader("Cache-Control", "no-store");
  resp->addHeader("X-PX1", "0");
  resp->addHeader("X-File-Size", String(size));
  resp->addHeader("X-Offset", String(off));
  r->send(resp);
}

static const char FILES_HTML[] PROGMEM = R"FILES(<!doctype html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Minespclone Files</title><style>
body{background:#101827;color:#e2e8f0;font:15px system-ui;max-width:900px;margin:auto;padding:12px}
a{color:#93c5fd;cursor:pointer}section{border:1px solid #475569;border-radius:8px;padding:10px;margin:10px 0}
table{width:100%;border-collapse:collapse}td,th{padding:4px 6px;border-bottom:1px solid #334155;text-align:left}td.n{text-align:right}
button{font:inherit;padding:5px 9px;margin:2px}pre{white-space:pre;overflow:auto;margin:6px 0;font:13px ui-monospace,monospace}
.bar{height:8px;background:#334155;border-radius:4px;overflow:hidden}.bar i{display:block;height:100%;background:#38bdf8}
.warn{background:#7c2d12;border-radius:6px;padding:6px;margin:6px 0}.mut{color:#94a3b8}input{font:inherit;padding:4px;width:7em}
</style></head><body>
<h2>Files <span class="mut" id="mode"></span></h2><a href="/">Remote controls</a> · <a href="/admin">Administration</a> · <a href="/bench">Benchmark</a>
<div id="warn" class="warn" hidden>A world is running: files are read-only (no rename, copy, move, delete, new folder or upload), and files may be mid-write, so reads are a snapshot. Stop the world in /admin to change files.</div>
<section><div id="crumbs"></div><div class="bar"><i id="use"></i></div><div id="fsinfo" class="mut"></div>
<table><thead><tr><th><input type="checkbox" id="all" style="width:auto"></th><th>Name</th><th class="n">Size</th><th></th></tr></thead><tbody id="rows"></tbody></table>
<div id="msg" class="mut" role="status"></div>
<button id="refresh">Refresh</button><button id="up">Up</button>
<button id="zip">Export ZIP (selected, or this folder)</button><button id="mapjson">Export map JSON (this world folder)</button>
<br><button id="mkdir" class="w">New folder</button><button id="upbtn" class="w">Upload files</button><input type="file" id="upfile" multiple hidden>
<label><input type="checkbox" id="overwrite" style="width:auto"> overwrite</label> <span class="mut">Transfers are PX1-compressed in flight.</span></section>
<section id="view" hidden><b id="vtitle"></b> <label><input type="checkbox" id="vfollow" style="width:auto"> Follow (live)</label> <button id="vtxt">Save as .txt</button><button id="vclose">Close</button>
<div id="vinfo" class="mut"></div><pre id="vbody" style="max-height:60vh"></pre></section>
<section id="info" hidden><b id="ititle"></b><pre id="itext"></pre></section>
<section id="hex" hidden><b id="htitle"></b> <input id="hoff" value="0"> <button id="hgo">Go</button><button id="hprev">Prev</button><button id="hnext">Next</button><pre id="hbody"></pre></section>
<script>
const $=id=>document.getElementById(id);let cwd='/',sel=new Set(),hexPath='',hexOff=0,hexSize=0,running=false,activeLog='';
// ---- PX1 (V63bm; V63do: format version 3, docs/PX1_SPEC.md): same as firmware px1.h.
// Stream = "PX1L",3,log2(window) 8..11 (V63dg; 10 = 1024 B, what this page's encoder writes) then blocks of a 24-bit header (0xA | raw-1:9 | payload bytes:11) + payload. Decoder state
// (history, LRU cache, last distance, pair list) carries across blocks; feed() takes any split.
const PX1_MAGIC=[80,88,49,76,3,10];
// V63do: the window picks the op layout. Near (<=1024 B): short LZ distance bits = log2(window), 110 = pair slots 32..63,
// 64 pairs. Far (2048 B): short LZ 9/5 bits, 110 = long LZ (count distance, VLQ length), 32 pairs.
function px1Layout(win){const far=win>=2048;return{far,sdb:far?9:(win<=256?8:win<=512?9:10),cap:far?32:64}}
function lruTouch(c,x){const i=c.indexOf(x);if(i>=0)c.splice(i,1);else if(c.length>=16)c.pop();c.unshift(x)}  // move-to-front, 16 entries
function pairTouch(P,d,l,cap){const i=P.findIndex(p=>p[0]===d&&p[1]===l);if(i>=0)P.splice(i,1);else if(P.length>=cap)P.pop();P.unshift([d,l])}  // cap (dist,len) pairs
class PX1Dec{constructor(){this.pend=new Uint8Array(0);this.magic=false;this.win=1024;this.lay=px1Layout(1024);this.hist=new Uint8Array(65536);this.n=0;this.abs=[];this.pairs=[];this.last=0;this.raw=0;this.packed=0}
 feed(chunk){const b=new Uint8Array(this.pend.length+chunk.length);b.set(this.pend);b.set(chunk,this.pend.length);let p=0;const out=[];
  if(!this.magic){if(b.length<6){this.pend=b;return new Uint8Array(0)}for(let i=0;i<5;i++)if(b[i]!==PX1_MAGIC[i])throw Error(i===4&&b[0]===80&&b[1]===88?'old PX1 v'+b[4]+' stream (before V63do): not readable':'not a PX1 stream');if(b[5]<8||b[5]>11)throw Error('PX1 window 2^'+b[5]+' not supported');this.win=1<<b[5];this.lay=px1Layout(this.win);this.magic=true;p=6}
  while(p+3<=b.length){const h=b[p]<<16|b[p+1]<<8|b[p+2];if(h>>>20!==10)throw Error('bad PX1 block at '+(this.packed+p));const raw=((h>>11)&511)+1,len=h&2047;
   if(p+3+len>b.length)break;this.block(b.subarray(p+3,p+3+len),raw,out);p+=3+len}
  this.packed+=p;this.pend=b.slice(p);this.raw+=out.length;return Uint8Array.from(out)}
 emit(x,out){this.hist[this.n&65535]=x;this.n++;lruTouch(this.abs,x);out.push(x)}
 block(pl,raw,out){let bp=0;const end=out.length+raw,S=this;
  const bit=()=>{if((bp>>3)>=pl.length)throw Error('PX1 block overrun');const v=(pl[bp>>3]>>(7-(bp&7)))&1;bp++;return v};
  const bits=k=>{let v=0;while(k--)v=v*2+bit();return v};
  const cnt=()=>{let q=bit(),v=bits(4);while(q){q=bit();v=v*128+bits(7)}return v+1};
  const vlq=()=>{let v=0;for(;;){const c=bit();v=v*128+bits(7);if(!c)return v+1}};
  const put=x=>{if(out.length>=end)throw Error('PX1 op longer than its block');S.emit(x,out)};
  const lz=(d,len)=>{if(!d||d>S.n||d>S.win)throw Error('PX1 LZ distance out of range');S.last=d;pairTouch(S.pairs,d,len,S.lay.cap);for(let k=0;k<len;k++)put(S.hist[(S.n-d)&65535])};
  while(out.length<end){const op=bits(3);
   if(op===0){const s=bits(8),dd=s&128?s-256:s,len=cnt();if(!S.last||!dd)throw Error('PX1 relative LZ without a distance');lz(S.last+dd,len)}
   else if(op===1){for(let k=cnt();k--;)put(bits(8))}
   else if(op===2){for(let k=cnt();k--;){const i=bits(4);if(i>=S.abs.length)throw Error('PX1 LRU index out of range');put(S.abs[i])}}
   else if(op===3){const k=bits(5);if(k>=S.pairs.length)throw Error('PX1 pair slot out of range');const pr=S.pairs[k];lz(pr[0],pr[1])}
   else if(op===4||op===5){const v=(op&1)<<13|bits(13),lb=14-S.lay.sdb;lz((v>>lb)+1,(v&((1<<lb)-1))+4)}
   else if(op===6){if(S.lay.far){const d=cnt();lz(d,vlq())}else{const k=bits(5)+32;if(k>=S.pairs.length)throw Error('PX1 pair slot out of range');const pr=S.pairs[k];lz(pr[0],pr[1])}}
   else{const len=cnt();if(!S.last)throw Error('PX1 continue without a distance');lz(S.last,len)}}}
 done(){return this.pend.length===0}}
function px1Decode(bytes){const d=new PX1Dec(),o=d.feed(bytes);if(!d.done())throw Error('PX1 stream ends mid-block');return o}
// Encoder: port of px1::Encoder, same choices byte for byte (1024 B window, so the near layout: short LZ 10/4 bits,
// 64 pairs, 110 = pair slots 32..63; 128x4 hash of 16-bit positions, lazy, relative search +-8, 256 B blocks).
function px1Encode(data){const W=1024,CH=256,SETS=128,WAYS=4,MG=8,RS=8,SDB=10,SML=3+(1<<(14-SDB)),CAP=64,out=[...PX1_MAGIC];let abs=[],pairs=[],last=0;const head=new Uint16Array(SETS*WAYS);
 const cb=c=>{let v=c-1,g=0;while(v>>>(4+7*g))g++;return 5+8*g},vg=x=>{let v=x-1,g=1;while(v>>>=7)g++;return g};
 const hash=i=>(Math.imul(data[i]<<16|data[i+1]<<8|data[i+2],2654435761)>>>20)%SETS;let ins=0;
 const insertTo=(lim,end)=>{for(;ins<lim&&ins+2<end;ins++){const s=hash(ins)*WAYS;for(let w=WAYS-1;w>0;w--)head[s+w]=head[s+w-1];head[s]=ins&65535}};
 const lenAt=(i,end,d)=>{if(!d||d>W||d>i)return 0;let l=0;while(i+l<end&&data[i+l]===data[i+l-d])l++;return l};
 const find=(i,end)=>{if(i+3>end)return[0,0];const s=hash(i)*WAYS;let best=0,bd=0;for(let w=0;w<WAYS;w++){const d=((i&65535)-head[s+w])&65535,l=lenAt(i,end,d);if(l>best||(l&&l===best&&d<bd)){best=l;bd=d}}return best>=4?[best,bd]:[0,0]};
 const usable=(l,d)=>d>(1<<SDB)?0:l>SML?SML:l,lzg=(l,d)=>8*l-16-MG;   // near layout: no long LZ, cut to the short op
 for(let start=0;start<data.length;start+=CH){const end=Math.min(start+CH,data.length),absB=abs.slice(),pairsB=pairs.map(p=>p.slice()),lastB=last;let bits=[];
  const put=(v,n)=>{for(let k=n-1;k>=0;k--)bits.push((v/2**k|0)&1)};const count=c=>{const v=c-1;let g=0;while(v>>>(4+7*g))g++;put(g?1:0,1);put((v/2**(7*g)|0)&15,4);for(let q=g;q>0;q--){put(q>1?1:0,1);put((v/2**(7*(q-1))|0)&127,7)}};
  const vlq=x=>{const v=x-1,g=vg(x);for(let i=g;i>0;i--){put(i>1?1:0,1);put((v/2**(7*(i-1))|0)&127,7)}};
  const raw=(a,b)=>{if(a>=b)return;put(1,3);count(b-a);for(let k=a;k<b;k++)put(data[k],8)};
  const lits=(a,b)=>{let rf=a,j=a;while(j<b){const sim=abs.slice();let k=0;while(j+k<b&&sim.indexOf(data[j+k])>=0){lruTouch(sim,data[j+k]);k++}k&=~1;
    if(k>=4&&3+cb(k)+4*k<8*k){raw(rf,j);put(2,3);count(k);for(let q=0;q<k;q++){put(abs.indexOf(data[j+q]),4);lruTouch(abs,data[j+q])}j+=k;rf=j}else{lruTouch(abs,data[j]);j++}}raw(rf,b)};
  let i=start,lit=start;
  while(i<end){insertTo(i,end);let kind=0,bl=0,bd=0,bg=0,rel=0,slot=0;
   const [l0,d]=find(i,end),l=usable(l0,d);if(l){const g=lzg(l,d);if(g>bg){kind=2;bl=l;bd=d;bg=g}}
   if(last){const cl=lenAt(i,end,last);if(cl){const g=8*cl-(3+cb(cl))-MG;if(g>bg){kind=3;bl=cl;bd=last;bg=g}}
    for(let dd=-RS;dd<=RS;dd++){if(!dd||last+dd<1)continue;const rd=last+dd,rl=lenAt(i,end,rd);if(!rl)continue;const g=8*rl-(11+cb(rl))-MG;if(g>bg){kind=4;bl=rl;bd=rd;bg=g;rel=dd}}}
   for(let k=0;k<pairs.length;k++){const pd=pairs[k][0],pln=pairs[k][1];if(i+pln>end||lenAt(i,end,pd)<pln)continue;const g=8*pln-8-MG;if(g>bg){kind=5;bl=pln;bd=pd;bg=g;slot=k}}
   if(!kind){i++;continue}
   if(kind>=2&&i+1<end){insertTo(i+1,end);const [l1,d2]=find(i+1,end),l2=usable(l1,d2);if(l2&&lzg(l2,d2)>bg+8){i++;continue}}
   lits(lit,i);
   {if(kind===3){put(7,3);count(bl)}else if(kind===4){put(0,3);put(rel&255,8);count(bl)}else if(kind===5){put(slot<32?3:6,3);put(slot&31,5)}
    else{put(2,2);put(bd-1,SDB);put(bl-4,14-SDB)}
    last=bd;pairTouch(pairs,bd,bl,CAP)}
   for(let k=0;k<bl;k++)lruTouch(abs,data[i+k]);i+=bl;lit=i}
  lits(lit,end);insertTo(end,end);
  if(bits.length>8*(3+CH+1)){abs=absB;pairs=pairsB;last=lastB;bits=[];raw(start,end);for(let k=start;k<end;k++)lruTouch(abs,data[k])}
  while(bits.length%8)bits.push(0);const pl=bits.length/8,h=(10<<20)|((end-start-1)<<11)|pl;out.push(h>>>16&255,h>>>8&255,h&255);
  for(let k=0;k<bits.length;k+=8){let v=0;for(let q=0;q<8;q++)v=v*2+bits[k+q];out.push(v)}}
 return Uint8Array.from(out)}

const join=(d,n)=>d==='/'?'/'+n:d+'/'+n,base=p=>p.slice(p.lastIndexOf('/')+1);
const say=t=>{$('msg').textContent=t};
async function getJSON(u){const r=await fetch(u,{cache:'no-store'});if(!r.ok)throw Error(u+' -> '+r.status+' '+await r.text());return r.json()}
const LIST_HARD_MAX=4000;/* server accepts start<=4096; exports must never be silently incomplete */
async function listDir(dir,cap){const out=[];let start=0,meta=null,truncated=false;for(;;){const j=await getJSON('/files/api/list?dir='+encodeURIComponent(dir)+'&start='+start);meta=j;for(const it of j.items){it.n=base(it.n);out.push(it)}
 if(cap&&out.length>cap){out.length=cap;truncated=true;break}
 if(!j.more)break;if(!j.items.length)throw Error('Listing stalled in '+dir);start=out.length;
 if(cap&&out.length>=cap){truncated=true;break}if(out.length>=LIST_HARD_MAX)throw Error('Too many entries in '+dir+' (>'+LIST_HARD_MAX+'); refusing to export an incomplete list')}return{items:out,meta,truncated}}
async function getBytes(path,off,len){const r=await fetch('/files/api/read?path='+encodeURIComponent(path)+'&off='+off+'&len='+len,{cache:'no-store'});if(!r.ok)throw Error('read '+r.status);return{bytes:new Uint8Array(await r.arrayBuffer()),size:+r.headers.get('X-File-Size')}}
// Downloads arrive as a PX1 stream (X-PX1: 1) and are decoded here; .px1 logs and the low-heap fallback come raw.
async function fetchTail(path,off){const r=await fetch('/files/api/download?path='+encodeURIComponent(path)+'&off='+off,{cache:'no-store'});if(!r.ok)throw Error('download '+path+' '+r.status+' '+await r.text());
 const b=new Uint8Array(await r.arrayBuffer());return{px1:r.headers.get('X-PX1')==='1',bytes:b,size:+r.headers.get('X-File-Size')}}
async function getFile(path){const t=await fetchTail(path,0);return t.px1?px1Decode(t.bytes):t.bytes}
// ---- mass fetch (V63bo): small files of one folder come as one bundle request (one PX1 stream with all of them),
// instead of one request each; larger files, lone files and any bundle that fails fall back to getFile().
const BUNDLE_SMALL=16384,BUNDLE_MIN_FILES=3;
function parseBundle(u8){const out=[],dv=new DataView(u8.buffer,u8.byteOffset,u8.byteLength),td=new TextDecoder();let p=0,next=0xFFFFFFFF,ended=false;
 while(p<u8.length){const t=u8[p];if(t===69){next=dv.getUint32(p+1,true);p+=5;ended=true;break}
  if(t!==70)throw Error('bad bundle record at '+p);const nl=u8[p+1],size=dv.getUint32(p+2+nl,true);
  out.push({name:td.decode(u8.subarray(p+2,p+2+nl)),data:u8.slice(p+6+nl,p+6+nl+size)});p+=6+nl+size}
 if(!ended||p!==u8.length)throw Error('bundle truncated');return {files:out,next}}
async function getFiles(files,progress){const res=new Map(),byDir=new Map(),dirOf=p=>p.slice(0,p.lastIndexOf('/'))||'/';let requests=0,wire=0;
 for(const f of files)if(f.size<=BUNDLE_SMALL){const d=dirOf(f.path);if(!byDir.has(d))byDir.set(d,[]);byDir.get(d).push(f)}
 for(const [dir,list] of byDir){if(list.length<BUNDLE_MIN_FILES)continue;const want=new Set(list.map(f=>f.path));let start=0;
  try{for(;;){const r=await fetch('/files/api/bundle?dir='+encodeURIComponent(dir)+'&start='+start+'&small='+BUNDLE_SMALL,{cache:'no-store'});
    if(!r.ok)throw Error('bundle '+r.status);const z=new Uint8Array(await r.arrayBuffer());requests++;wire+=z.length;const b=parseBundle(px1Decode(z));
    for(const x of b.files){const p=join(dir,x.name);if(want.has(p))res.set(p,x.data)}
    if(progress)progress(res.size,files.length);if(b.next===0xFFFFFFFF)break;start=b.next}}catch(e){/* the rest of this folder goes one by one */}}
 for(const f of files)if(!res.has(f.path)){res.set(f.path,await getFile(f.path));requests++;if(progress)progress(res.size,files.length)}
 getFiles.last={requests,files:files.length};return res}
async function walk(dir,out){const {items}=await listDir(dir,0);for(const it of items){const p=join(dir,it.n);if(it.d)await walk(p,out);else out.push({path:p,size:it.s})}return out}
async function show(dir){try{say('Loading...');const {items,meta,truncated}=await listDir(dir,600);cwd=dir;sel.clear();$('all').checked=false;
 items.sort((a,b)=>b.d-a.d||a.n.localeCompare(b.n));$('warn').hidden=!meta.running;running=!!meta.running;activeLog=meta.log||'';
 $('mode').textContent=running?'(read-only: world running)':'';for(const b of document.querySelectorAll('.w'))b.disabled=running;
 $('use').style.width=(meta.total?100*meta.used/meta.total:0)+'%';$('fsinfo').textContent=`LittleFS ${meta.used} / ${meta.total} B used · free ${meta.total-meta.used} B · free heap ${meta.heap} B`+(activeLog?` · recording ${activeLog}`:'');
 const c=$('crumbs');c.textContent='';let acc='';const root=document.createElement('a');root.textContent='/';root.onclick=()=>show('/');c.append(root);
 for(const part of dir.split('/').filter(Boolean)){acc+='/'+part;const p=acc,a=document.createElement('a');a.textContent=part;a.onclick=()=>show(p);c.append(' / ',a)}
 const tb=$('rows');tb.textContent='';for(const it of items){const p=join(dir,it.n),tr=tb.insertRow();
  const cb=document.createElement('input');cb.type='checkbox';cb.style.width='auto';cb.onchange=()=>{cb.checked?sel.add(p):sel.delete(p)};tr.insertCell().append(cb);
  const nc=tr.insertCell();if(it.d){const a=document.createElement('a');a.textContent=it.n+'/';a.onclick=()=>show(p);nc.append(a)}else nc.textContent=it.n;
  const sc=tr.insertCell();sc.className='n';sc.textContent=it.d?'':it.s;const ac=tr.insertCell();
  const acts=it.d?[]:[['View',()=>viewOpen(p)],['Props',()=>props(p)],['Hex',()=>hexOpen(p)],['Download',()=>download(p)]];
  if(!it.d&&/\.px1$/.test(p))acts.push(['.px1',()=>{location.href='/files/api/download?path='+encodeURIComponent(p)}]);
  for(const [t,f,w] of [...acts,['Rename',()=>renameP(p),1],['Copy',()=>copyP(p),1],['Move',()=>moveP(p),1],['Delete',()=>deleteP(p,it.d),1]]){
   const b=document.createElement('button');b.textContent=t;b.onclick=f;if(w){b.className='w';b.disabled=running||(t!=='Copy'&&(p===activeLog||activeLog.startsWith(p+'/')))}ac.append(b)}}
 say(items.length+' entries'+(truncated?' (display capped at 600; exports still include every file)':''))}catch(e){say(String(e))}}
$('all').onchange=e=>{for(const cb of document.querySelectorAll('#rows input')){if(cb.checked!==e.target.checked)cb.click()}};
$('refresh').onclick=()=>show(cwd);$('up').onclick=()=>show(cwd.slice(0,cwd.lastIndexOf('/'))||'/');
// ---- hex viewer
async function hexOpen(p){hexPath=p;hexOff=0;$('hex').hidden=false;$('htitle').textContent=p;await hexDraw()}
async function hexDraw(){try{const {bytes,size}=await getBytes(hexPath,hexOff,256);hexSize=size;$('hoff').value=hexOff;let s='';
 for(let i=0;i<bytes.length;i+=16){const row=bytes.subarray(i,i+16);let h='',a='';for(const v of row){h+=v.toString(16).padStart(2,'0')+' ';a+=v>=32&&v<127?String.fromCharCode(v):'.'}
  s+=(hexOff+i).toString(16).padStart(8,'0')+'  '+h.padEnd(48)+' '+a+'\n'}
 $('hbody').textContent=s+'\n'+hexSize+' bytes total'}catch(e){$('hbody').textContent=String(e)}}
$('hgo').onclick=()=>{const v=parseInt($('hoff').value.trim().replace(/^0x/i,''),/^0x/i.test($('hoff').value.trim())?16:10);hexOff=Math.max(0,isNaN(v)?0:v&~15);hexDraw()};
$('hprev').onclick=()=>{hexOff=Math.max(0,hexOff-256);hexDraw()};$('hnext').onclick=()=>{if(hexOff+256<hexSize){hexOff+=256;hexDraw()}};
// ---- properties and R55 / meta inspection (parsed here, in the browser)
const dvv=b=>new DataView(b.buffer,b.byteOffset,b.byteLength);
function fnv(bytes,seed){let h=seed;for(const v of bytes)h=Math.imul(h^v,16777619);return h>>>0}
function recHash(k,p){return fnv(p,Math.imul(Math.imul(2166136261^k,16777619)^p.length,16777619))}
function rec(b,off,k){if(off+10>b.length)return{err:'truncated header'};const v=dvv(b),n=v.getUint16(off+4,true);
 if(!(b[off]===77&&b[off+1]===82&&b[off+3]===1&&b[off+2]<64&&n<=260))return{err:'bad header'};if(k!==undefined&&b[off+2]!==k)return{err:'key mismatch'};
 if(off+10+n>b.length)return{err:'truncated payload',key:b[off+2]};
 return{key:b[off+2],n,ok:v.getUint32(off+6,true)===recHash(b[off+2],b.subarray(off+10,off+10+n)),next:off+10+n}}
function inspectR55(b){const L=[];const v=dvv(b);let good=0,bad=0;
 if(b.length>=260&&v.getUint32(0,true)===0x3535524d){L.push('R55 snapshot (indexed)');for(let k=0;k<64;k++){const p=v.getUint32(4+k*4,true);if(!p)continue;const r=rec(b,p,k);
   if(r.err||!r.ok){bad++;L.push(`  key ${k} @${p}: ${r.err||'CHECKSUM MISMATCH'}`)}else good++}
  L.push(`${good} records OK, ${bad} damaged`)}
 else{L.push('R55 record log (dirty overlay / backup)');let off=0;while(off<b.length){const r=rec(b,off);if(r.err){L.push(`  @${off}: ${r.err} (torn tail?)`);bad++;break}
   if(!r.ok){bad++;L.push(`  key ${r.key} @${off}: CHECKSUM MISMATCH`)}else good++;off=r.next}L.push(`${good} records OK, ${bad} damaged`)}
 return L.join('\n')}
function inspectMeta(b){if(b.length!==48&&b.length!==40)return'Unexpected metadata length '+b.length;const v=dvv(b);
 const magic=v.getUint32(0,true);if(magic!==(b.length===48?0x4d435345:0x4d433959))return'Metadata magic mismatch';
 const pl=[0,1,2,3,4].map(i=>v.getFloat32(16+4*i,true).toFixed(2));
 return`height ${b[4]} · columns ${b[5]} · baseGround ${b[6]} · water ${b[7]}\norigin ${v.getInt32(8,true)}, ${v.getInt32(12,true)} · player ${pl.join(', ')}\npreset ${b[36]}`+(b.length===48?` · seed ${v.getUint32(40,true)} · generator ${b[44]}`:'')}
async function props(p){$('info').hidden=false;$('ititle').textContent=p;$('itext').textContent='Loading...';try{
 const st=await getJSON('/files/api/stat?path='+encodeURIComponent(p));let t=`size ${st.size} B`;const head=(await getBytes(p,0,16)).bytes;
 t+='\nfirst bytes '+[...head].map(v=>v.toString(16).padStart(2,'0')).join(' ');
 if(/\.r55$/.test(p)){if(st.size>98304)t+='\n(too large to inspect here)';else t+='\n'+inspectR55(await getFile(p))}
 else if(/meta\.(bin|bak|tmp)$/.test(p)&&st.size<=64)t+='\n'+inspectMeta(await getFile(p));
 $('itext').textContent=t}catch(e){$('itext').textContent=String(e)}}
// ---- ZIP export (store method, no external libraries)
const crcT=(()=>{const t=new Uint32Array(256);for(let n=0;n<256;n++){let c=n;for(let k=0;k<8;k++)c=c&1?0xedb88320^(c>>>1):c>>>1;t[n]=c>>>0}return t})();
const crc32=b=>{let c=0xffffffff;for(const v of b)c=crcT[(c^v)&255]^(c>>>8);return(c^0xffffffff)>>>0};
function zipStore(entries){const te=new TextEncoder(),d=new Date(),dt=((d.getFullYear()-1980)<<9|(d.getMonth()+1)<<5|d.getDate())&0xffff,tm=(d.getHours()<<11|d.getMinutes()<<5|d.getSeconds()>>1)&0xffff;
 const parts=[],cen=[];let off=0;for(const e of entries){const nm=te.encode(e.name),crc=crc32(e.data),lh=new Uint8Array(30),v=dvv(lh);
  v.setUint32(0,0x04034b50,true);v.setUint16(4,20,true);v.setUint16(6,0x0800,true);v.setUint16(8,0,true);v.setUint16(10,tm,true);v.setUint16(12,dt,true);v.setUint32(14,crc,true);v.setUint32(18,e.data.length,true);v.setUint32(22,e.data.length,true);v.setUint16(26,nm.length,true);
  parts.push(lh,nm,e.data);const ch=new Uint8Array(46),c=dvv(ch);c.setUint32(0,0x02014b50,true);c.setUint16(4,20,true);c.setUint16(6,20,true);c.setUint16(8,0x0800,true);c.setUint16(12,tm,true);c.setUint16(14,dt,true);c.setUint32(16,crc,true);c.setUint32(20,e.data.length,true);c.setUint32(24,e.data.length,true);c.setUint16(28,nm.length,true);c.setUint32(42,off,true);
  cen.push(ch,nm);off+=30+nm.length+e.data.length}
 let cs=0;for(const p of cen)cs+=p.length;const end=new Uint8Array(22),ev=dvv(end);ev.setUint32(0,0x06054b50,true);ev.setUint16(8,entries.length,true);ev.setUint16(10,entries.length,true);ev.setUint32(12,cs,true);ev.setUint32(16,off,true);
 return new Blob([...parts,...cen,end],{type:'application/zip'})}
function save(blob,name){const a=document.createElement('a');a.href=URL.createObjectURL(blob);a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(a.href),10000)}
async function collect(){let files=[];if(sel.size){const picked=[...sel].filter(p=>![...sel].some(q=>q!==p&&p.startsWith(q+'/')));
 for(const p of picked){const st=await getJSON('/files/api/stat?path='+encodeURIComponent(p));if(st.dir)await walk(p,files);else files.push({path:p,size:st.size})}}else await walk(cwd,files);
 const seen=new Set();files=files.filter(f=>!seen.has(f.path)&&seen.add(f.path));return files}
$('zip').onclick=async()=>{try{const files=await collect();if(!files.length){say('Nothing to export');return}
 const got=await getFiles(files,(n,t)=>say(`Fetching ${n}/${t}...`)),out=files.map(f=>({name:f.path.slice(1),data:got.get(f.path)}));
 save(zipStore(out),'minespclone-files.zip');say(`Exported ${out.length} files in ${getFiles.last.requests} requests`)}catch(e){say(String(e))}};
// ---- map JSON bundle: the format web/map.js already imports (world folder /wN is remapped to /w0)
function b64(b){let s='';for(let i=0;i<b.length;i+=8192)s+=String.fromCharCode(...b.subarray(i,i+8192));return btoa(s)}
$('mapjson').onclick=async()=>{try{const m=/^\/w(\d+)$/.exec(cwd);if(!m){say('Open a world folder such as /w0 first');return}
 const all=await walk(cwd,[]),bundle={version:1,files:{}},skipped=[];
 const files=all.filter(f=>{const n=base(f.path);const ok=n==='meta.bin'||/^r_-?\d+_-?\d+(_(dirty|bak|temp))?\.r55$/.test(n);if(!ok)skipped.push(n);return ok});
 const got=await getFiles(files,(n,t)=>say(`Fetching ${n}/${t}...`));let i=0;for(const f of files){bundle.files['/w0/'+base(f.path)]=b64(got.get(f.path));i++}
 if(!bundle.files['/w0/meta.bin']){say('No meta.bin in this folder; not a complete world');return}
 save(new Blob([JSON.stringify(bundle)],{type:'application/json'}),`world-w${m[1]}-map.json`);say(`Exported ${i} files for the map${skipped.length?'; skipped '+skipped.join(', '):''}`)}catch(e){say(String(e))}};
// ---- file operations (queued on the ESP, run by its main loop; refused while a world runs)
async function fileOp(op,path,to){const q='/files/api/op?op='+op+'&path='+encodeURIComponent(path)+(to?'&to='+encodeURIComponent(to):'');
 const r=await fetch(q,{method:'POST'});if(r.status!==202){say(op+': '+await r.text());return false}const {seq}=await r.json();
 for(let i=0;i<600;i++){await new Promise(f=>setTimeout(f,i<5?100:500));const s=await getJSON('/files/api/opstatus');if(s.seq===seq&&s.state===3){say(s.msg);await show(cwd);return !!s.ok}}
 say(op+': still running; refresh later');return false}
const parentOf=p=>p.slice(0,p.lastIndexOf('/'))||'/';
function renameP(p){const n=prompt('New name for '+base(p),base(p));if(n&&n!==base(p)&&!n.includes('/'))fileOp('move',p,join(parentOf(p),n))}
function copyP(p){const t=prompt('Copy '+p+' to (full path)',p.replace(/(\.[^./]*)?$/,'_copy$1'));if(t)fileOp('copy',p,t)}
function moveP(p){const d=prompt('Move '+base(p)+' into folder',parentOf(p));if(d)fileOp('move',p,join(d.replace(/\/$/,'')||'/',base(p)))}
function deleteP(p,dir){if(confirm('Delete '+p+(dir?' and everything inside it':'')+'?'))fileOp('delete',p)}
$('mkdir').onclick=()=>{const n=prompt('New folder name in '+cwd);if(n&&!n.includes('/'))fileOp('mkdir',join(cwd,n))};
// Download = the original bytes, PX1 in flight. A .px1 log is saved as its decoded .txt (the ".px1" button keeps it packed).
async function download(p){try{say('Downloading '+p+'...');const t=await fetchTail(p,0),isLog=/\.px1$/.test(p),b=t.px1||isLog?px1Decode(t.bytes):t.bytes;
 save(new Blob([b]),isLog?base(p).replace(/\.px1$/,'.txt'):base(p));say(`Downloaded ${base(p)}: ${b.length} B`+(t.px1||isLog?` (${t.bytes.length} B in flight, PX1)`:''))}catch(e){say(String(e))}}
// ---- upload: compressed here, decoded by the ESP while it writes
async function uploadFile(f){const data=new Uint8Array(await f.arrayBuffer()),z=px1Encode(data);
 const q='/files/api/upload?path='+encodeURIComponent(join(cwd,f.name))+'&size='+data.length+($('overwrite').checked?'&overwrite=1':'');
 const r=await fetch(q,{method:'POST',headers:{'Content-Type':'application/octet-stream'},body:z});
 return `${f.name}: `+(r.ok?`${data.length} B sent as ${z.length} B PX1`:await r.text())}
$('upbtn').onclick=()=>$('upfile').click();
$('upfile').onchange=async e=>{const out=[];for(const f of e.target.files){say('Uploading '+f.name+'...');try{out.push(await uploadFile(f))}catch(x){out.push(f.name+': '+x)}}e.target.value='';await show(cwd);say(out.join(' · '))};
// ---- text viewer with live follow. A .px1 log is fetched raw from the last offset and fed to one persistent
// decoder (a block cut mid-way waits for the rest). Other files: each poll returns a fresh PX1 stream of the
// new tail. Following the session being recorded asks the ESP to flush its log first, so new lines show within
// about 2 s instead of at the next Log to Flash interval.
let view=null;
function viewStep(v,t){let bytes;
 if(t.px1){bytes=px1Decode(t.bytes);v.off+=bytes.length}          // PX1 of the raw tail: offset counts raw bytes
 else{bytes=v.dec?v.dec.feed(t.bytes):t.bytes;v.off+=t.bytes.length}  // raw file bytes (a .px1 log, or fallback)
 v.wire+=t.bytes.length;v.size=t.size;v.text+=v.td.decode(bytes,{stream:true});
 if(v.text.length>400000)v.text=v.text.slice(-300000);return bytes.length}
async function viewPoll(v){if(view!==v)return;try{
  if(v.path===activeLog&&$('vfollow').checked){await fetch('/files/api/logflush',{method:'POST'});await new Promise(f=>setTimeout(f,300))}
  const t=await fetchTail(v.path,v.off);viewStep(v,t);
  const body=$('vbody'),atEnd=body.scrollTop+body.clientHeight>=body.scrollHeight-20;body.textContent=v.text;if(atEnd)body.scrollTop=body.scrollHeight;
  $('vinfo').textContent=`${v.size} B on flash`+(v.dec?` · ${v.dec.raw} B of text (${v.dec.raw?Math.round(100*v.dec.packed/v.dec.raw):0}%)`:'')+` · ${v.wire} B received`+(v.path===activeLog?' · session being recorded':'')}
 catch(e){$('vinfo').textContent=String(e)}
 if($('vfollow').checked&&view===v)v.timer=setTimeout(()=>viewPoll(v),2000)}
function viewOpen(p){if(view&&view.timer)clearTimeout(view.timer);view={path:p,off:0,wire:0,size:0,text:'',td:new TextDecoder(),dec:/\.px1$/.test(p)?new PX1Dec():null};
 $('view').hidden=false;$('vtitle').textContent=p;$('vbody').textContent='';$('vfollow').checked=p===activeLog;viewPoll(view)}
$('vfollow').onchange=()=>{if(view){clearTimeout(view.timer);viewPoll(view)}};
$('vclose').onclick=()=>{if(view)clearTimeout(view.timer);view=null;$('view').hidden=true};
$('vtxt').onclick=()=>{if(view)save(new Blob([view.text],{type:'text/plain'}),base(view.path).replace(/\.px1$/,'')+'.txt')};
show('/');

</script></body></html>)FILES";

static void fileRoutes() {
  // Routes match the exact path (route_table.h), so registration order does not matter. (The old per-route
  // ESPAsyncWebServer handlers matched "/files/..." too, which is why the page had to come last.)
  MSC_ROUTE("/files/api/list", HTTP_GET, filesApiList);
  MSC_ROUTE("/files/api/stat", HTTP_GET, filesApiStat);
  MSC_ROUTE("/files/api/read", HTTP_GET, filesApiRead);
  MSC_ROUTE("/files/api/download", HTTP_GET, filesApiDownload);
  MSC_ROUTE("/files/api/op", HTTP_POST, filesApiOp);
  MSC_ROUTE("/files/api/opstatus", HTTP_GET, filesApiOpStatus);
  MSC_ROUTE("/files/api/upload", HTTP_POST, filesApiUpload);   // body: filesUploadBody via MscRouter::handleBody
  MSC_ROUTE("/files/api/logflush", HTTP_POST, filesApiLogFlush);
  MSC_ROUTE("/files/api/bundle", HTTP_GET, filesApiBundle);        // V63bo: small files of a folder, one PX1 stream
  MSC_ROUTE("/files", HTTP_GET, [](AsyncWebServerRequest* r) { if (adminAuth(r)) r->send_P(200, "text/html", FILES_HTML); });
}
