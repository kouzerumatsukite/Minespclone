#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <new>

struct LunaIO {
  uint32_t opens, seeks, reads, writes, syncs, exists, sizes, readBytes, writeBytes;
  uint32_t bdReads, bdProgs, bdErases, bdSyncs, bdReadBytes, bdProgBytes;
};
static LunaIO lio = {};
extern "C" size_t luna_largest_free();
#define ENGINE_IRAM
#define ENGINE_FLASH
#define PLATFORM_SEEK_CUR 1
#define platformSnprintf snprintf
#define platformLog(...) printf(__VA_ARGS__)
struct PlatformFile {
  File file;
  explicit operator bool() const { return bool(file); }
};
static inline PlatformFile platformOpen(const char* p,const char* m) {
  ++lio.opens; PlatformFile f; f.file=LittleFS.open(p,m); return f;
}
static inline size_t platformFileWrite(PlatformFile& f,const uint8_t* p,size_t n,const char* =nullptr) {
  ++lio.writes;size_t v=f.file.write(p,n);lio.writeBytes+=v;return v;
}
static inline int platformFileRead(PlatformFile& f,uint8_t* p,size_t n,const char* =nullptr) {
  ++lio.reads;int v=f.file.read(p,n);if(v>0)lio.readBytes+=v;return v;
}
static inline size_t platformFileSize(PlatformFile& f,const char* =nullptr) {++lio.sizes;return f.file.size();}
static inline bool platformFileSeek(PlatformFile& f,uint32_t n,int mode,const char* =nullptr) {
  ++lio.seeks;return f.file.seek(n,mode==1?SeekCur:mode==2?SeekEnd:SeekSet);
}
static inline bool platformFileTruncate(PlatformFile& f,uint32_t n,const char* =nullptr) {return f.file.truncate(n);}
static inline void platformFileFlush(PlatformFile& f,const char* =nullptr) {++lio.syncs;f.file.flush();}
static inline void platformFileClose(PlatformFile& f,const char* =nullptr) {f.file.close();}
static inline bool platformFinishWrite(PlatformFile& f,const char* =nullptr) {
  if(!f)return false;++lio.syncs;
#ifdef SOL_EOF_CHECKED_SYNC
  return f.file.finishChecked();
#else
  f.file.flush();f.file.close();return true;
#endif
}
static inline bool platformExists(const char* p){++lio.exists;return LittleFS.exists(p);}
static inline void platformMkdir(const char* p){LittleFS.mkdir(p);}
static inline bool platformRemove(const char* p){return LittleFS.remove(p);}
static inline bool platformRename(const char* a,const char* b){return LittleFS.rename(a,b);}
static inline void platformRemoveDirectory(const char*) {}
using PlatformRegionVisitor = void (*)(const char*,void*);
static inline void platformVisitRegionFiles(const char* p,PlatformRegionVisitor fn,void* ctx) {
  Dir d=LittleFS.openDir(p);
  while(d.next()) {String s=d.fileName();if(s.startsWith("r_"))fn(s.c_str(),ctx);}
}
static inline uint32_t platformFreeHeap(){return nosdk_free_heap_bytes();}
static inline uint32_t platformMicros(){return micros();}
static inline void platformYield(){}
static inline bool platformSavePollCancel(bool){return false;}
static inline uint8_t platformReadByte(const uint8_t* p){return *p;}
static inline uint32_t platformReadWord(const uint32_t* p){return *p;}
static inline void platformBeginPixels(){}
static inline void platformEndPixels(){}
static inline void platformPixels(int,int,int,int,uint16_t*){}
static inline void platformSaveUiBegin(const char*,unsigned,uint16_t,unsigned){}
static inline void platformSaveUiProgress(const char*,unsigned,uint16_t,unsigned){}
static inline void platformSaveUiClearMap(unsigned){}
static inline void platformSaveUiPaintRect(unsigned,unsigned,unsigned,unsigned,uint8_t){}
static inline void platformSaveUiReset(){}
static inline void saveConfig(){}
