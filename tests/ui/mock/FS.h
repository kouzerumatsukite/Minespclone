#pragma once
#include <cstdlib>
// Host-backed LittleFS mock (rooted at g_fs_root) with the File/Dir/FSInfo surface the firmware uses.
#include <string>
#include <vector>
#include <stdio.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include <stdint.h>
#include "Arduino.h"
enum SeekMode { SeekSet = 0, SeekCur = 1, SeekEnd = 2 };
#define FILE_READ "r"
#define FILE_WRITE "w"
#define FILE_APPEND "a"
static std::string g_fs_root = "/tmp/mock_fs";
static size_t g_mock_fs_used = 0;   // reported by LittleFS.info() (V63be flash guard tests)
static inline std::string mockRp(const char* p) { return g_fs_root + (p[0] == '/' ? "" : "/") + p; }
// V63gn: the desktop / web device builds (desktop/device_host.h) use this layer too: no shell, and MinGW's mkdir
// takes one argument.
static inline int mockMkdir(const std::string& p) {
#if defined(_WIN32)
  return ::mkdir(p.c_str());
#else
  return ::mkdir(p.c_str(), 0755);
#endif
}
static inline void mockRemoveTree(const std::string& p) {
  struct stat st;
  if (stat(p.c_str(), &st) != 0) return;
  if (S_ISDIR(st.st_mode)) {
    std::vector<std::string> names;
    if (DIR* d = opendir(p.c_str())) { while (dirent* e = readdir(d)) if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) names.push_back(e->d_name); closedir(d); }
    for (const std::string& n : names) mockRemoveTree(p + "/" + n);
    ::rmdir(p.c_str());
  } else ::remove(p.c_str());
}
struct FSInfo { size_t totalBytes = 2072576, usedBytes = 0, blockSize = 4096, pageSize = 256; size_t maxOpenFiles = 5, maxPathLength = 32; };
class File {
  FILE* f_ = nullptr; std::string path_; bool dir_ = false;
public:
  File() {}
  File(FILE* f, const std::string& p, bool d = false) : f_(f), path_(p), dir_(d) {}
  File(File&& o) : f_(o.f_), path_(o.path_), dir_(o.dir_) { o.f_ = nullptr; }
  File(const File&) = delete;
  File& operator=(File&& o) { if (this != &o) { close(); f_ = o.f_; path_ = o.path_; dir_ = o.dir_; o.f_ = nullptr; } return *this; }
  ~File() { close(); }
  explicit operator bool() const { return f_ != nullptr || dir_; }
  void close() { if (f_) fclose(f_); f_ = nullptr; }
  size_t size() { if (!f_) return 0; long p = ftell(f_); fseek(f_, 0, SEEK_END); long n = ftell(f_); fseek(f_, p, SEEK_SET); return (size_t)n; }
  int available() { return f_ ? (int)(size() - (size_t)ftell(f_)) : 0; }
  int read(uint8_t* b, size_t n) { return f_ ? (int)fread(b, 1, n, f_) : -1; }
  int read() { uint8_t c; return f_ && fread(&c, 1, 1, f_) == 1 ? c : -1; }
  int peek() { int c = read(); if (c >= 0) fseek(f_, -1, SEEK_CUR); return c; }
  size_t write(const uint8_t* b, size_t n) { return f_ ? fwrite(b, 1, n, f_) : 0; }
  size_t write(uint8_t c) { return write(&c, 1); }
  size_t print(const char* s) { return write((const uint8_t*)s, strlen(s)); }
  bool seek(uint32_t o, SeekMode m = SeekSet) { return f_ && fseek(f_, o, m == SeekSet ? SEEK_SET : m == SeekCur ? SEEK_CUR : SEEK_END) == 0; }
  size_t position() { return f_ ? (size_t)ftell(f_) : 0; }
  bool truncate(uint32_t n) { if (!f_) return false; fflush(f_); return ftruncate(fileno(f_), n) == 0; }
  void flush() { if (f_) fflush(f_); }
  bool isDirectory() { return dir_; }
  const char* name() { return path_.c_str(); }
};
class Dir {
  std::vector<std::string> names_; size_t i_ = (size_t)-1; std::string base_;
public:
  Dir() {}
  Dir(const std::string& base) : base_(base) {
    if (DIR* d = opendir(base.c_str())) { while (dirent* e = readdir(d)) { if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) names_.push_back(e->d_name); } closedir(d); }
    std::sort(names_.begin(), names_.end());
  }
  bool next() { return ++i_ < names_.size(); }
  String fileName() { return String(names_[i_].c_str()); }
  size_t fileSize() { struct stat st; return stat((base_ + "/" + names_[i_]).c_str(), &st) == 0 ? (size_t)st.st_size : 0; }
  bool isDirectory() { struct stat st; return stat((base_ + "/" + names_[i_]).c_str(), &st) == 0 && S_ISDIR(st.st_mode); }
  bool isFile() { return !isDirectory(); }
  void close() {}
};
struct MockLittleFS {
  bool begin() { mockMkdir(g_fs_root); return true; }
  int formats = 0;                                   // V63cu: factory reset test
  void end() {}
  bool format() { ++formats; mockRemoveTree(g_fs_root); return mockMkdir(g_fs_root) == 0; }
  bool exists(const char* p) { struct stat st; return stat(mockRp(p).c_str(), &st) == 0; }
  bool mkdir(const char* p) { return mockMkdir(mockRp(p)) == 0; }
  bool rmdir(const char* p) { return ::rmdir(mockRp(p).c_str()) == 0; }
  bool remove(const char* p) { return ::remove(mockRp(p).c_str()) == 0; }
  bool rename(const char* a, const char* b) {
#if defined(_WIN32)
    ::remove(mockRp(b).c_str());                     // LittleFS replaces the target; Windows rename() does not
#endif
    return ::rename(mockRp(a).c_str(), mockRp(b).c_str()) == 0;
  }
  bool info(FSInfo& i) { i = FSInfo(); i.usedBytes = g_mock_fs_used; return true; }
  size_t usedBytes() { return 0; }
  size_t totalBytes() { return 2072576; }
  Dir openDir(const char* p) { return Dir(mockRp(p)); }
  Dir openDir(const String& p) { return Dir(mockRp(p.c_str())); }
  File open(const char* p, const char* mode = "r") {
    std::string rp = mockRp(p); struct stat st;
    if (mode[0] == 'r' && stat(rp.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) return File(nullptr, p, true);
    FILE* f = fopen(rp.c_str(), mode[0] == 'r' ? "rb" : mode[0] == 'a' ? "ab+" : "wb+");
    return File(f, p);
  }
  File open(const String& p, const char* mode = "r") { return open(p.c_str(), mode); }
};
namespace fs { using File = ::File; }
