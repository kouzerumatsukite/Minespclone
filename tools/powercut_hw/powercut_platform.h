#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <new>

// Power-cut test platform adapter, derived from tools/luna_lfs_platform.h (#156/#168).
// Differences: no I/O counters; the sync policy is chosen per store at run time
// (production R55 ignores sync errors, R6E1 needs the checked sync); a planted
// "silently dropped write" fault for the verifier self-check (PC_PLANT builds only).
static bool pcCheckedSync=false;
static bool pcDropNextWrite=false;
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
  PlatformFile f; f.file=LittleFS.open(p,m); return f;
}
static inline size_t platformFileWrite(PlatformFile& f,const uint8_t* p,size_t n,const char* =nullptr) {
  if(pcDropNextWrite){pcDropNextWrite=false;return n;}
  size_t v=f.file.write(p,n);return v;
}
static inline int platformFileRead(PlatformFile& f,uint8_t* p,size_t n,const char* =nullptr) {
  int v=f.file.read(p,n);return v;
}
static inline size_t platformFileSize(PlatformFile& f,const char* =nullptr) {return f.file.size();}
static inline bool platformFileSeek(PlatformFile& f,uint32_t n,int mode,const char* =nullptr) {
  return f.file.seek(n,mode==1?SeekCur:mode==2?SeekEnd:SeekSet);
}
static inline bool platformFileTruncate(PlatformFile& f,uint32_t n,const char* =nullptr) {return f.file.truncate(n);}
static inline void platformFileFlush(PlatformFile& f,const char* =nullptr) {f.file.flush();}
static inline void platformFileClose(PlatformFile& f,const char* =nullptr) {f.file.close();}
static inline bool platformFinishWrite(PlatformFile& f,const char* =nullptr) {
  if(!f)return false;
  if(pcCheckedSync)return f.file.finishChecked();
  f.file.flush();f.file.close();return true; // as device_platform.h: the sync result is ignored
}
static inline bool platformExists(const char* p){return LittleFS.exists(p);}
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
