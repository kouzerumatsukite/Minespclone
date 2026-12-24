#pragma once
// Native desktop platform shim for the shared Minespclone engine.
// This is deliberately independent of SDL2: D0 validates engine portability first.
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>
#include <limits>
#if !defined(_WIN32)
#include <unistd.h>
#include <sys/types.h>
#else
#include <io.h>
#endif

#include "../firmware/minespclone/src/app/device_diagnostics.h" // non-Arduino no-op diagnostics backend

#ifndef ENGINE_IRAM
#define ENGINE_IRAM
#endif
#ifndef ENGINE_FLASH
#define ENGINE_FLASH
#endif
#ifndef PLATFORM_SEEK_CUR
#define PLATFORM_SEEK_CUR 1
#endif

static inline uint32_t millis() {
  using namespace std::chrono;
  static const auto start = steady_clock::now();
  return (uint32_t)duration_cast<milliseconds>(steady_clock::now() - start).count();
}
static inline uint32_t micros() {
  using namespace std::chrono;
  static const auto start = steady_clock::now();
  return (uint32_t)duration_cast<microseconds>(steady_clock::now() - start).count();
}

struct NativeSerial {
  void printf(const char* fmt, ...) {
    va_list ap; va_start(ap, fmt); std::vprintf(fmt, ap); va_end(ap);
  }
  void println(const char* s = "") { std::puts(s); }
};
static NativeSerial Serial;

static inline std::filesystem::path nativePath(const char* p) {
  std::string s = p ? p : "";
  while (!s.empty() && (s.front() == '/' || s.front() == '\\')) s.erase(s.begin());
  return std::filesystem::path("saves") / std::filesystem::path(s);
}

struct PlatformFile {
  FILE* fp = nullptr;
  explicit operator bool() const { return fp != nullptr; }
};

static inline PlatformFile platformOpen(const char* path, const char* mode) {
  PlatformFile f;
  const auto p = nativePath(path);
  std::error_code ec;
  if (mode && (mode[0] == 'w' || mode[0] == 'a'))
    std::filesystem::create_directories(p.parent_path(), ec);
  // The shared storage API uses LittleFS-style modes ("r", "w", "a", "r+")
  // for byte records. Windows CRT text mode translates 0x0A to CRLF on
  // write and treats 0x1A as EOF on read. All offsets and lengths are bytes.
  if (!mode || !*mode) return f;
  std::string binary_mode(mode);
  if (binary_mode.find('b') == std::string::npos) binary_mode += 'b';
  f.fp = std::fopen(p.string().c_str(), binary_mode.c_str());
  return f;
}
static inline size_t platformFileWrite(PlatformFile& f, const uint8_t* data, size_t len, const char* = nullptr) {
  return f.fp ? std::fwrite(data, 1, len, f.fp) : 0;
}
static inline int platformFileRead(PlatformFile& f, uint8_t* data, size_t len, const char* = nullptr) {
  return f.fp ? (int)std::fread(data, 1, len, f.fp) : 0;
}
static inline size_t platformFileSize(PlatformFile& f, const char* = nullptr) {
  if (!f.fp) return 0;
  const long here = std::ftell(f.fp);
  if (here < 0 || std::fseek(f.fp, 0, SEEK_END) != 0) return 0;
  const long end = std::ftell(f.fp);
  std::fseek(f.fp, here, SEEK_SET);
  return end < 0 ? 0 : (size_t)end;
}
static inline bool platformFileSeek(PlatformFile& f, uint32_t offset, int mode, const char* = nullptr) {
  if (!f.fp) return false;
  const int origin = mode == PLATFORM_SEEK_CUR ? SEEK_CUR : SEEK_SET;
  return std::fseek(f.fp, (long)offset, origin) == 0;
}
static inline bool platformFileTruncate(PlatformFile& f, uint32_t size, const char* = nullptr) {
  if (!f.fp || std::fflush(f.fp) != 0) return false;
#if defined(_WIN32)
  return _chsize_s(_fileno(f.fp), size) == 0;
#else
  return ::ftruncate(fileno(f.fp), (off_t)size) == 0;
#endif
}
static inline void platformFileFlush(PlatformFile& f, const char* = nullptr) { if (f.fp) std::fflush(f.fp); }
static inline void platformFileClose(PlatformFile& f, const char* = nullptr) {
  if (f.fp) std::fclose(f.fp);
  f.fp = nullptr;
}
static inline bool platformFinishWrite(PlatformFile& f, const char* path = nullptr) {
  if (!f.fp) return false;
  const bool ok = std::fflush(f.fp) == 0;
  platformFileClose(f, path);
  return ok;
}
static inline bool platformExists(const char* p) { return std::filesystem::exists(nativePath(p)); }
static inline void platformMkdir(const char* p) {
  std::error_code ec; std::filesystem::create_directories(nativePath(p), ec);
}
static inline bool platformRemove(const char* p) {
  std::error_code ec; return std::filesystem::remove(nativePath(p), ec) && !ec;
}
static inline bool platformRename(const char* a, const char* b) {
  std::error_code ec;
  auto dst = nativePath(b); std::filesystem::create_directories(dst.parent_path(), ec); ec.clear();
  std::filesystem::rename(nativePath(a), dst, ec); return !ec;
}
static inline void platformRemoveDirectory(const char* p) {
  std::error_code ec; std::filesystem::remove_all(nativePath(p), ec);
}
using PlatformRegionVisitor = void (*)(const char*, void*);
static inline void platformVisitRegionFiles(const char* dir, PlatformRegionVisitor visit, void* context) {
  const auto root = nativePath(dir);
  std::error_code ec;
  if (!std::filesystem::exists(root, ec)) return;
  for (std::filesystem::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
    if (!it->is_regular_file(ec)) continue;
    const std::string base = it->path().filename().string();
    if (base.rfind("r_", 0) != 0) continue;
    if (!(base.size() >= 4 && base.compare(base.size()-4, 4, ".r55") == 0) &&
        !(base.size() >= 10 && base.compare(base.size()-10, 10, "_dirty.r55") == 0)) continue;
    const std::string logical = std::string(dir) + "/" + base;
    visit(logical.c_str(), context);
  }
}

static inline uint32_t platformFreeHeap() { return 512U * 1024U * 1024U; }
static inline uint32_t platformMicros() { return micros(); }
static inline void platformYield() {}
static inline bool platformSavePollCancel(bool) { return false; }
static inline uint8_t platformReadByte(const uint8_t* p) { return *p; }
static inline uint32_t platformReadWord(const uint32_t* p) { return *p; }
#define platformLog(...) std::printf(__VA_ARGS__)

static uint16_t native_framebuffer[128 * 128] = {};
static inline void platformBeginPixels() {}
static inline void platformEndPixels() {}
static inline void platformPixels(int x, int y, int w, int h, uint16_t* pixels) {
  if (!pixels || x < 0 || y < 0 || x+w > 128 || y+h > 128) return;
  for (int row=0; row<h; ++row)
    std::memcpy(native_framebuffer + (y+row)*128 + x, pixels + row*w, (size_t)w*sizeof(uint16_t));
}
static inline void platformSaveUiBegin(const char*, unsigned, uint16_t, unsigned) {}
static inline void platformSaveUiProgress(const char*, unsigned, uint16_t, unsigned) {}
static inline void platformSaveUiClearMap(unsigned) {}
static inline void platformSaveUiPaintRect(unsigned, unsigned, unsigned, unsigned, uint8_t) {}
static inline void platformSaveUiReset() {}
static inline void saveConfig() {}
