#pragma once
// Upstream LittleFS v2.9.3 (BSD-3-Clause, ARMmbed/littlefs-project) wrapper
// for Minespclone nosdk8266 over bare-metal SPI flash (nosdk_flash_*).
//
// Flash partition (4 MiB ESP8266 default: 0x200000..0x3F7FFF = 2,016 KiB):
//   - Base sector: 512 (0x200000)
//   - Block size:  4096 B (4 KiB SPI flash erase sector)
//   - Block count: 504 (2,016 KiB usable; leaves 0x3FB000 EEPROM & 0x3FC000 RF cal untouched)
//   - Read/prog/cache size: 256 B (4-byte aligned for SPIRead/SPIWrite), lookahead: 16 B
//
// Unlimited files (bounded only by free flash space), full wear leveling,
// power-loss resilience, and on-disk LittleFS v2 format compatibility.
// Static DRAM footprint: ~820 B (.bss) instead of 8.2 KiB.

#include <Arduino.h>
#include "../littlefs/lfs.h"

#ifndef NOSDK_FS_BASE_SECTOR
#define NOSDK_FS_BASE_SECTOR 512u   /* 0x200000 on 4 MiB flash */
#endif
#ifndef NOSDK_FS_BLOCK_COUNT
#define NOSDK_FS_BLOCK_COUNT 504u   /* 504 x 4 KiB = 2,016 KiB (0x200000..0x3F7FFF) */
#endif

enum SeekMode { SeekSet = 0, SeekCur = 1, SeekEnd = 2 };

struct FSInfo {
  size_t totalBytes    = 0;
  size_t usedBytes     = 0;
  size_t blockSize     = 4096;
  size_t pageSize      = 256;
  size_t maxOpenFiles  = 8;
  size_t maxPathLength = 63;
};

struct NosdkLittleFS;

namespace nosdk_lfs_detail {
#ifdef MINESPCLONE_R55_WRITE_PROBE_COUNTERS
struct WriteProbe { uint32_t programs=0,bytes=0,erases=0; };
static WriteProbe writeProbe;
#endif

static inline const char* stripSlash(const char* p) {
  if (!p) return "";
  while (*p == '/') ++p;
  return p;
}

static inline int bdRead(const struct lfs_config* c, lfs_block_t block,
                         lfs_off_t off, void* buffer, lfs_size_t size) {
  (void)c;
  const uint32_t addr = (uint32_t)(NOSDK_FS_BASE_SECTOR + block) * 4096u + (uint32_t)off;
  return nosdk_flash_read(addr, buffer, (uint32_t)size) == 0 ? LFS_ERR_OK : LFS_ERR_IO;
}

static inline int bdProg(const struct lfs_config* c, lfs_block_t block,
                         lfs_off_t off, const void* buffer, lfs_size_t size) {
  (void)c;
  const uint32_t addr = (uint32_t)(NOSDK_FS_BASE_SECTOR + block) * 4096u + (uint32_t)off;
#ifdef MINESPCLONE_R55_WRITE_PROBE_COUNTERS
  ++writeProbe.programs;writeProbe.bytes+=uint32_t(size);
#endif
  return nosdk_flash_write(addr, buffer, (uint32_t)size) == 0 ? LFS_ERR_OK : LFS_ERR_IO;
}

static inline int bdErase(const struct lfs_config* c, lfs_block_t block) {
  (void)c;
#ifdef MINESPCLONE_R55_WRITE_PROBE_COUNTERS
  ++writeProbe.erases;
#endif
  return nosdk_flash_erase_sector((uint32_t)(NOSDK_FS_BASE_SECTOR + block)) == 0 ? LFS_ERR_OK : LFS_ERR_IO;
}

static inline int bdSync(const struct lfs_config* c) {
  (void)c;
  return LFS_ERR_OK;
}

} // namespace nosdk_lfs_detail

class File {
 public:
  struct Impl {
    lfs_t* lfs = nullptr;
    lfs_file_t file = {};
    lfs_file_config fcfg = {};
    uint8_t cache[256] = {};
    bool open = false;
    bool is_dir = false;
    int refcount = 1;
    char path[64] = {};

    ~Impl() { close(); }
    void close() {
      if (open && lfs && !is_dir) {
        lfs_file_close(lfs, &file);
      }
      open = false;
      lfs = nullptr;
    }
  };

  File() = default;
  explicit File(Impl* p) : impl_(p) {}
  File(const File& o) : impl_(o.impl_) { if (impl_) ++impl_->refcount; }
  File(File&& o) noexcept : impl_(o.impl_) { o.impl_ = nullptr; }
  File& operator=(const File& o) {
    if (this != &o) {
      release();
      impl_ = o.impl_;
      if (impl_) ++impl_->refcount;
    }
    return *this;
  }
  File& operator=(File&& o) noexcept {
    if (this != &o) {
      release();
      impl_ = o.impl_;
      o.impl_ = nullptr;
    }
    return *this;
  }
  ~File() { release(); }

  operator bool() const { return impl_ && impl_->open; }
  bool isDirectory() const { return impl_ && impl_->is_dir; }
  const char* name() const { return impl_ ? impl_->path : ""; }

  size_t size() const {
    if (!impl_ || !impl_->open || impl_->is_dir) return 0;
    lfs_soff_t sz = lfs_file_size(impl_->lfs, &impl_->file);
    return sz > 0 ? (size_t)sz : 0;
  }

  size_t position() const {
    if (!impl_ || !impl_->open || impl_->is_dir) return 0;
    lfs_soff_t pos = lfs_file_tell(impl_->lfs, &impl_->file);
    return pos > 0 ? (size_t)pos : 0;
  }

  int available() const {
    if (!impl_ || !impl_->open || impl_->is_dir) return 0;
    const size_t sz = size();
    const size_t pos = position();
    return sz > pos ? (int)(sz - pos) : 0;
  }

  int read() {
    uint8_t b = 0;
    return read(&b, 1) == 1 ? (int)b : -1;
  }

  size_t read(uint8_t* dst, size_t n) {
    if (!impl_ || !impl_->open || impl_->is_dir || !dst || !n) return 0;
    lfs_ssize_t got = lfs_file_read(impl_->lfs, &impl_->file, dst, (lfs_size_t)n);
    return got > 0 ? (size_t)got : 0;
  }

  size_t write(uint8_t b) { return write(&b, 1); }

  size_t write(const uint8_t* src, size_t n) {
    if (!impl_ || !impl_->open || impl_->is_dir || !src || !n) return 0;
    lfs_ssize_t put = lfs_file_write(impl_->lfs, &impl_->file, src, (lfs_size_t)n);
    return put > 0 ? (size_t)put : 0;
  }

  size_t write(const char* s) {
    return s ? write((const uint8_t*)s, strlen(s)) : 0;
  }

  size_t print(const char* s) { return write(s); }
  size_t print(const String& s) { return write((const uint8_t*)s.c_str(), s.length()); }
  size_t println(const char* s = "") { return write(s) + write("\n"); }

  bool seek(uint32_t pos, SeekMode mode = SeekSet) {
    if (!impl_ || !impl_->open || impl_->is_dir) return false;
    int whence = LFS_SEEK_SET;
    if (mode == SeekCur) whence = LFS_SEEK_CUR;
    else if (mode == SeekEnd) whence = LFS_SEEK_END;
    return lfs_file_seek(impl_->lfs, &impl_->file, (lfs_soff_t)pos, whence) >= 0;
  }

  bool truncate(uint32_t new_size) {
    if (!impl_ || !impl_->open || impl_->is_dir) return false;
    return lfs_file_truncate(impl_->lfs, &impl_->file, (lfs_off_t)new_size) == LFS_ERR_OK;
  }

  bool syncChecked() {
    return impl_ && impl_->open && !impl_->is_dir &&
           lfs_file_sync(impl_->lfs, &impl_->file) == LFS_ERR_OK;
  }

  void flush() { (void)syncChecked(); }

  void close() {
    if (impl_) impl_->close();
  }

 private:
  void release() {
    if (impl_) {
      if (--impl_->refcount == 0) delete impl_;
      impl_ = nullptr;
    }
  }
  Impl* impl_ = nullptr;
};

class Dir {
 public:
  Dir() = default;
  Dir(NosdkLittleFS* fs, lfs_t* lfs, const char* prefix);
  Dir(const Dir&) = delete;
  Dir& operator=(const Dir&) = delete;
  Dir(Dir&& o) noexcept
      : fs_(o.fs_), lfs_(o.lfs_), dir_(o.dir_), open_(o.open_), has_entry_(o.has_entry_), info_(o.info_) {
    memcpy(prefix_, o.prefix_, sizeof(prefix_));
    memcpy(full_name_, o.full_name_, sizeof(full_name_));
    o.open_ = false;
    o.lfs_ = nullptr;
  }
  Dir& operator=(Dir&& o) noexcept {
    if (this != &o) {
      close();
      fs_ = o.fs_; lfs_ = o.lfs_; dir_ = o.dir_; open_ = o.open_;
      has_entry_ = o.has_entry_; info_ = o.info_;
      memcpy(prefix_, o.prefix_, sizeof(prefix_));
      memcpy(full_name_, o.full_name_, sizeof(full_name_));
      o.open_ = false;
      o.lfs_ = nullptr;
    }
    return *this;
  }
  ~Dir() { close(); }

  void close() {
    if (open_ && lfs_) {
      lfs_dir_close(lfs_, &dir_);
    }
    open_ = false;
    has_entry_ = false;
  }

  bool next() {
    if (!open_ || !lfs_) return false;
    for (;;) {
      int rc = lfs_dir_read(lfs_, &dir_, &info_);
      if (rc <= 0) {
        has_entry_ = false;
        return false;
      }
      if (strcmp(info_.name, ".") == 0 || strcmp(info_.name, "..") == 0) continue;
      has_entry_ = true;
      if (prefix_[0] == '\0') {
        snprintf(full_name_, sizeof(full_name_), "/%s", info_.name);
      } else {
        snprintf(full_name_, sizeof(full_name_), "/%s/%s", prefix_, info_.name);
      }
      return true;
    }
  }

  String fileName() const { return has_entry_ ? String(info_.name) : String(); }
  size_t fileSize() const { return (has_entry_ && info_.type == LFS_TYPE_REG) ? (size_t)info_.size : 0; }
  bool isFile() const { return has_entry_ && info_.type == LFS_TYPE_REG; }
  bool isDirectory() const { return has_entry_ && info_.type == LFS_TYPE_DIR; }
  File openFile(const char* mode) const;

 private:
  NosdkLittleFS* fs_ = nullptr;
  lfs_t* lfs_ = nullptr;
  lfs_dir_t dir_ = {};
  bool open_ = false;
  bool has_entry_ = false;
  lfs_info info_ = {};
  char prefix_[64] = {};
  char full_name_[96] = {};
};

struct NosdkLittleFS {
  bool begin() {
    if (mounted_) return true;
    initConfig();
    if (lfs_mount(&lfs_, &cfg_) == LFS_ERR_OK) {
      mounted_ = true;
      return true;
    }
    if (lfs_format(&lfs_, &cfg_) != LFS_ERR_OK) return false;
    if (lfs_mount(&lfs_, &cfg_) != LFS_ERR_OK) return false;
    mounted_ = true;
    return true;
  }

  void end() {
    if (mounted_) {
      lfs_unmount(&lfs_);
      mounted_ = false;
    }
  }

  bool format() {
    if (mounted_) {
      lfs_unmount(&lfs_);
      mounted_ = false;
    }
    initConfig();
    if (lfs_format(&lfs_, &cfg_) != LFS_ERR_OK) return false;
    if (lfs_mount(&lfs_, &cfg_) != LFS_ERR_OK) return false;
    mounted_ = true;
    return true;
  }

  bool info(FSInfo& out) {
    out.blockSize = 4096;
    out.pageSize = 256;
    out.maxOpenFiles = 8;
    out.maxPathLength = 63;
    out.totalBytes = (size_t)NOSDK_FS_BLOCK_COUNT * 4096u;
    if (!mounted_) { out.usedBytes = 0; return false; }
    lfs_ssize_t blocks = lfs_fs_size(&lfs_);
    out.usedBytes = blocks > 0 ? (size_t)blocks * 4096u : 0;
    return true;
  }

  bool exists(const char* path) {
    if (!mounted_ || !path) return false;
    const char* p = nosdk_lfs_detail::stripSlash(path);
    if (!p[0]) return true;
    lfs_info st = {};
    return lfs_stat(&lfs_, p, &st) == LFS_ERR_OK;
  }
  bool exists(const String& path) { return exists(path.c_str()); }

  bool mkdir(const char* path) {
    if (!mounted_ || !path) return false;
    const char* p = nosdk_lfs_detail::stripSlash(path);
    if (!p[0]) return true;
    int rc = lfs_mkdir(&lfs_, p);
    return rc == LFS_ERR_OK || rc == LFS_ERR_EXIST;
  }
  bool mkdir(const String& path) { return mkdir(path.c_str()); }

  bool rmdir(const char* path) {
    if (!mounted_ || !path) return false;
    const char* p = nosdk_lfs_detail::stripSlash(path);
    if (!p[0]) return false;
    return lfs_remove(&lfs_, p) == LFS_ERR_OK;
  }
  bool rmdir(const String& path) { return rmdir(path.c_str()); }

  bool remove(const char* path) {
    if (!mounted_ || !path) return false;
    const char* p = nosdk_lfs_detail::stripSlash(path);
    if (!p[0]) return false;
    return lfs_remove(&lfs_, p) == LFS_ERR_OK;
  }
  bool remove(const String& path) { return remove(path.c_str()); }

  bool rename(const char* from, const char* to) {
    if (!mounted_ || !from || !to) return false;
    const char* f = nosdk_lfs_detail::stripSlash(from);
    const char* t = nosdk_lfs_detail::stripSlash(to);
    if (!f[0] || !t[0]) return false;
    ensureParentDirs(t);
    return lfs_rename(&lfs_, f, t) == LFS_ERR_OK;
  }

  File open(const char* path, const char* mode = "r") {
    if (!mounted_ || !path || !mode) return File();
    const char* p = nosdk_lfs_detail::stripSlash(path);
    if (!p[0]) return File();

    int flags = 0;
    const bool plus = strchr(mode, '+') != nullptr;
    if (mode[0] == 'r') {
      flags = plus ? LFS_O_RDWR : LFS_O_RDONLY;
    } else if (mode[0] == 'w') {
      flags = (plus ? LFS_O_RDWR : LFS_O_WRONLY) | LFS_O_CREAT | LFS_O_TRUNC;
    } else if (mode[0] == 'a') {
      flags = (plus ? LFS_O_RDWR : LFS_O_WRONLY) | LFS_O_CREAT | LFS_O_APPEND;
    } else {
      return File();
    }

    if (flags & LFS_O_CREAT) ensureParentDirs(p);

    File::Impl* impl = new File::Impl();
    if (!impl) return File();
    impl->lfs = &lfs_;
    impl->fcfg.buffer = impl->cache;
    snprintf(impl->path, sizeof(impl->path), "/%s", p);

    if (lfs_file_opencfg(&lfs_, &impl->file, p, flags, &impl->fcfg) != LFS_ERR_OK) {
      delete impl;
      return File();
    }
    impl->open = true;
    return File(impl);
  }
  File open(const String& path, const char* mode = "r") { return open(path.c_str(), mode); }

  Dir openDir(const char* path) {
    return Dir(this, mounted_ ? &lfs_ : nullptr, path);
  }
  Dir openDir(const String& path) { return openDir(path.c_str()); }

 private:
  void initConfig() {
    memset(&cfg_, 0, sizeof(cfg_));
    cfg_.read = nosdk_lfs_detail::bdRead;
    cfg_.prog = nosdk_lfs_detail::bdProg;
    cfg_.erase = nosdk_lfs_detail::bdErase;
    cfg_.sync = nosdk_lfs_detail::bdSync;
    cfg_.read_size = 256;
    cfg_.prog_size = 256;
    cfg_.block_size = 4096;
    cfg_.block_count = NOSDK_FS_BLOCK_COUNT;
    cfg_.block_cycles = 500;
    cfg_.cache_size = 256;
    cfg_.lookahead_size = 16;
    cfg_.read_buffer = read_buf_;
    cfg_.prog_buffer = prog_buf_;
    cfg_.lookahead_buffer = lookahead_buf_;
  }

  void ensureParentDirs(const char* rel_path) {
    char tmp[64];
    size_t len = strlen(rel_path);
    if (len >= sizeof(tmp)) len = sizeof(tmp) - 1;
    memcpy(tmp, rel_path, len);
    tmp[len] = '\0';
    for (size_t i = 1; i < len; ++i) {
      if (tmp[i] == '/') {
        tmp[i] = '\0';
        lfs_mkdir(&lfs_, tmp);
        tmp[i] = '/';
      }
    }
  }

  lfs_t lfs_ = {};
  lfs_config cfg_ = {};
  uint8_t read_buf_[256] = {};
  uint8_t prog_buf_[256] = {};
  uint8_t lookahead_buf_[16] = {};
  bool mounted_ = false;
};

inline Dir::Dir(NosdkLittleFS* fs, lfs_t* lfs, const char* prefix) : fs_(fs), lfs_(lfs) {
  if (!lfs_) return;
  const char* p = nosdk_lfs_detail::stripSlash(prefix);
  size_t len = strlen(p);
  while (len > 0 && p[len - 1] == '/') --len;
  if (len >= sizeof(prefix_)) len = sizeof(prefix_) - 1;
  memcpy(prefix_, p, len);
  prefix_[len] = '\0';
  if (lfs_dir_open(lfs_, &dir_, prefix_) == LFS_ERR_OK) {
    open_ = true;
  }
}

inline File Dir::openFile(const char* mode) const {
  return (fs_ && has_entry_ && info_.type == LFS_TYPE_REG) ? fs_->open(full_name_, mode) : File();
}

static NosdkLittleFS LittleFS;
using FS = NosdkLittleFS;
