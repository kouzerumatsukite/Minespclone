// Freestanding wasm platform adapter; no Arduino or WASI dependencies.
#include <stdint.h>
#include <stddef.h>
#define ENGINE_FREESTANDING
#define ENGINE_BROWSER_LIMITS
#define ENGINE_IRAM
#define ENGINE_FLASH
#define PLATFORM_SEEK_CUR 1
#define TRAVERSAL_PROFILE 1
#include "../firmware/minespclone/src/core/types.h" // browser ray budget for trace storage
#include "../firmware/minespclone/src/app/device_diagnostics.h" // no-op browser diagnostics contract
extern "C" {
float sinf(float); float cosf(float); float tanf(float);
uint32_t hostMicros();
int hostOpen(const char*,int); int hostSize(int); int hostRead(int,int,void*,int); int hostWrite(int,int,const void*,int); int hostTruncate(int,int); int hostClose(int);
int hostExists(const char*); int hostRename(const char*,const char*); int hostNextDirty(const char*,char*,int); int hostRegionFileAt(const char*,int,char*,int); void hostRemove(const char*);
void* memset(void* p,int v,size_t n){auto b=(unsigned char*)p;while(n--)*b++=v;return p;}
void* memcpy(void* p,const void* q,size_t n){auto b=(unsigned char*)p;auto a=(const unsigned char*)q;while(n--)*b++=*a++;return p;}
int memcmp(const void* p,const void* q,size_t n){auto a=(const unsigned char*)p;auto b=(const unsigned char*)q;while(n--){if(*a!=*b)return *a-*b;++a;++b;}return 0;}
char* strncpy(char* p,const char* q,size_t n){auto b=p;while(n&&*q){*b++=*q++;--n;}while(n--)*b++=0;return p;}
size_t strlen(const char* p){size_t n=0;while(p[n])++n;return n;}
int strcmp(const char* a,const char* b){while(*a&&*a==*b){++a;++b;}return (unsigned char)*a-(unsigned char)*b;}
char* strcpy(char* a,const char* b){char* p=a;while((*p++=*b++)){}return a;}
char* strrchr(const char* s,int c){const char* found=nullptr;do{if(*s==c)found=s;}while(*s++);return (char*)found;}
long strtol(const char* s,char** end,int base){bool neg=false;if(*s=='-'||*s=='+'){neg=*s=='-';++s;}long v=0;while(*s>='0'&&*s<='9'){v=v*base+(*s-'0');++s;}if(end)*end=(char*)s;return neg?-v:v;}
}
static float floorf(float x){return __builtin_floorf(x);}
static float sqrtf(float x){return __builtin_sqrtf(x);}
static float hypotf(float x,float y){return sqrtf(x*x+y*y);}
static float roundf(float x){return x<0?-floorf(-x+0.5f):floorf(x+0.5f);}
static int abs(int x){return x<0?-x:x;}
// Engine owns big allocations (pool + lane workspace) and small allocations (texel cache, edge buffers).
alignas(16) static unsigned char arena[2][1400000];
static size_t used[2];
alignas(16) static unsigned char small_arena[4][4096];
static size_t small_used[4];
// Window metadata can coexist with the old window during a safe resize.
// Keep it separate from the two large pool/workspace allocations.
static void *browserWindowAllocate(size_t n);
static void browserWindowFree(void *p);
static void* malloc(size_t n){
  if(n<=sizeof(small_arena[0])){for(int i=0;i<4;++i)if(!small_used[i]){small_used[i]=n?n:1;return small_arena[i];}}
  if(n>sizeof(arena[0]))return nullptr;
  for(int i=0;i<2;++i)if(!used[i]){used[i]=n?n:1;return arena[i];}
  return nullptr;
}
static void free(void* p){
  for(int i=0;i<4;++i)if(p==small_arena[i]){small_used[i]=0;return;}
  for(int i=0;i<2;++i)if(p==arena[i]){used[i]=0;return;}
}
namespace std {struct nothrow_t{}; static const nothrow_t nothrow={};}
void* operator new[](size_t n,const std::nothrow_t&) noexcept{return malloc(n);}
void operator delete[](void* p) noexcept{free(p);}
// Only the engine's %u and %ld path formats are needed.
static int snprintf(char* out,size_t cap,const char* fmt,...){__builtin_va_list ap;__builtin_va_start(ap,fmt);size_t n=0;auto put=[&](char c){if(n+1<cap)out[n]=c;++n;};while(*fmt){if(*fmt!='%'){put(*fmt++);continue;}++fmt;bool signedLong=*fmt=='l';if(signedLong)++fmt;uint32_t v;if(signedLong){long x=__builtin_va_arg(ap,long);if(x<0){put('-');v=0u-(uint32_t)x;}else v=x;}else v=__builtin_va_arg(ap,unsigned);if(*fmt)++fmt;char tmp[16];int j=0;do{tmp[j++]=char('0'+v%10);v/=10;}while(v);while(j)put(tmp[--j]);}__builtin_va_end(ap);if(cap)out[n<cap?n:cap-1]=0;return n;}
struct PlatformFile {int id=0,pos=0;explicit operator bool()const{return id>0;}size_t size()const{return hostSize(id);}size_t read(uint8_t*p,size_t n){int k=hostRead(id,pos,p,(int)n);if(k>0)pos+=k;return k>0?(size_t)k:0;}size_t write(const uint8_t*p,size_t n){int k=hostWrite(id,pos,p,(int)n);if(k>0)pos+=k;return k>0?(size_t)k:0;}bool seek(size_t n,int){const size_t current=pos<0?size()+1:(size_t)pos;if(current>size()||n>size()-current)return false;pos+=(int)n;return true;}bool truncate(size_t n){if(!id||n>0x7fffffffU||!hostTruncate(id,(int)n))return false;if((size_t)pos>n)pos=(int)n;return true;}void close(){if(id){hostClose(id);id=0;}}};
static PlatformFile platformOpen(const char*p,const char*m){PlatformFile f;const int mode=m[0]=='w'?1:m[0]=='a'?2:(m[1]=='+'?3:0);f.id=hostOpen(p,mode);if(f.id&&m[0]=='a')f.pos=(int)f.size();return f;}
static int platformFileRead(PlatformFile& f,uint8_t*p,size_t n,const char* =nullptr){return (int)f.read(p,n);}
static size_t platformFileWrite(PlatformFile& f,const uint8_t*p,size_t n,const char* =nullptr){return f.write(p,n);}
static size_t platformFileSize(PlatformFile& f,const char* =nullptr){return f.size();}
static bool platformFileSeek(PlatformFile& f,uint32_t n,int mode,const char* =nullptr){return mode==PLATFORM_SEEK_CUR&&f.seek(n,mode);}
static bool platformFileTruncate(PlatformFile& f,uint32_t n,const char* =nullptr){return f.truncate(n);}
static void platformFileClose(PlatformFile& f,const char* =nullptr){f.close();}
static bool platformFinishWrite(PlatformFile& f,const char* =nullptr){int id=f.id;if(!id)return true;int ok=hostClose(id);f.id=0;return ok!=0;}
static bool platformExists(const char*p){return hostExists(p);}
static void platformMkdir(const char*){}
static void platformRemoveDirectory(const char*p){hostRemove(p);}
static bool platformRemove(const char*p){hostRemove(p);return !hostExists(p);}
static bool platformRename(const char*a,const char*b){return hostRename(a,b);}
static bool platformNextDirty(const char*d,char*p,size_t n){return hostNextDirty(d,p,n);}
static inline void platformYield();
using PlatformRegionVisitor = void (*)(const char*,void*);
static void platformVisitRegionFiles(const char* dir,PlatformRegionVisitor visit,void* context){
 char path[64];for(int i=0;hostRegionFileAt(dir,i,path,sizeof(path));++i)visit(path,context);
}
static void platformSaveUiBegin(const char*,unsigned,uint16_t,unsigned){}
static void platformSaveUiProgress(const char*,unsigned,uint16_t,unsigned){}
static void platformSaveUiClearMap(unsigned){}
static void platformSaveUiPaintRect(unsigned,unsigned,unsigned,unsigned,uint8_t){}
static void platformSaveUiReset(){}
static uint32_t platformFreeHeap(){return (uint32_t)(2*sizeof(arena[0])-used[0]-used[1]);}
static uint32_t platformMicros(){return hostMicros();}
static void platformYield(){}
// Shared world code uses these Arduino-shaped services; keep their browser
// implementations local to this adapter rather than importing Arduino headers.
static uint32_t millis(){return hostMicros()/1000U;}
static float fabsf(float x){return __builtin_fabsf(x);}
static int isfinite(float x){return __builtin_isfinite(x);}
struct BrowserSerialShim { template<class... T> void printf(const char*,T...){} };
static BrowserSerialShim Serial;
// Minimal scanf subset used only by the in-engine console command parser.
static int sscanf(const char* src,const char* fmt,...){
 __builtin_va_list ap;__builtin_va_start(ap,fmt);int assigned=0;
 while(*fmt){
  if(*fmt==' '||*fmt=='\t'||*fmt=='\n'){while(*fmt==' '||*fmt=='\t'||*fmt=='\n')++fmt;while(*src==' '||*src=='\t'||*src=='\n')++src;continue;}
  if(*fmt!='%'){if(*src++!=*fmt++){break;}continue;}
  ++fmt;bool suppress=false;if(*fmt=='*'){suppress=true;++fmt;}int width=0;while(*fmt>='0'&&*fmt<='9'){width=width*10+(*fmt-'0');++fmt;}char spec=*fmt++;if(spec=='s'){
   while(*src==' '||*src=='\t'||*src=='\n')++src;if(!*src)break;char* out=suppress?nullptr:__builtin_va_arg(ap,char*);int n=0,lim=width?width:0x7fffffff;while(*src&&*src!=' '&&*src!='\t'&&*src!='\n'&&n<lim){if(out)out[n]=*src;++src;++n;}if(out){out[n]=0;++assigned;}
  }else if(spec=='c'){
   if(!*src)break;char* out=nullptr;if(!suppress)out=__builtin_va_arg(ap,char*);if(!suppress){*out=*src;++assigned;}++src;
  }else if(spec=='f'){
   while(*src==' '||*src=='\t'||*src=='\n')++src;bool neg=false;if(*src=='+'||*src=='-'){neg=*src=='-';++src;}double v=0.0;bool any=false;while(*src>='0'&&*src<='9'){v=v*10.0+(*src++-'0');any=true;}if(*src=='.'){++src;double scale=0.1;while(*src>='0'&&*src<='9'){v+=(*src++-'0')*scale;scale*=0.1;any=true;}}if(!any)break;int exp=0;bool eneg=false;if(*src=='e'||*src=='E'){const char* save=src++;if(*src=='+'||*src=='-'){eneg=*src=='-';++src;}if(*src<'0'||*src>'9')src=save;else{while(*src>='0'&&*src<='9'){if(exp<38)exp=exp*10+(*src-'0');++src;}double m=1.0;while(exp--)m*=10.0;v=eneg?v/m:v*m;}}if(neg)v=-v;if(!suppress){float* out=__builtin_va_arg(ap,float*);*out=(float)v;++assigned;}
  }else break;
 }
 __builtin_va_end(ap);return assigned;
}
static bool platformSavePollCancel(bool){return false;}
static uint8_t platformReadByte(const uint8_t*p){return *p;}
static uint32_t platformReadWord(const uint32_t*p){return *p;}
static char labConsoleLog[8192];
static unsigned labConsoleLogLen=0;
static void labLogChar(char c){if(labConsoleLogLen>=sizeof(labConsoleLog)-2){unsigned drop=labConsoleLogLen/2;for(unsigned i=0;i<labConsoleLogLen-drop;++i)labConsoleLog[i]=labConsoleLog[i+drop];labConsoleLogLen-=drop;}labConsoleLog[labConsoleLogLen++]=c;labConsoleLog[labConsoleLogLen]=0;}
static void labLogText(const char*s){if(!s)s="(null)";while(*s)labLogChar(*s++);}
static void platformLog(const char*fmt,...){
 __builtin_va_list ap;__builtin_va_start(ap,fmt);
 while(*fmt){if(*fmt!='%'){labLogChar(*fmt++);continue;}++fmt;if(*fmt=='%'){labLogChar('%');++fmt;continue;}
  bool lng=false;if(*fmt=='l'){lng=true;++fmt;}if(*fmt=='.'){while(*fmt&&((*fmt>='0'&&*fmt<='9')||*fmt=='.'))++fmt;}
  char spec=*fmt?*fmt++:0;
  if(spec=='s'){labLogText(__builtin_va_arg(ap,const char*));continue;}
  if(spec=='c'){labLogChar((char)__builtin_va_arg(ap,int));continue;}
  if(spec=='f'){double d=__builtin_va_arg(ap,double);if(d<0){labLogChar('-');d=-d;}unsigned v=(unsigned)d;char b[16];int n=0;do{b[n++]=char('0'+v%10);v/=10;}while(v&&n<15);while(n)labLogChar(b[--n]);continue;}
  if(spec=='d'||spec=='i'||spec=='u'||spec=='x'){long long v;if(lng)v=spec=='u'||spec=='x'?(long long)__builtin_va_arg(ap,unsigned long):(long long)__builtin_va_arg(ap,long);else v=spec=='u'||spec=='x'?(long long)__builtin_va_arg(ap,unsigned):(long long)__builtin_va_arg(ap,int);bool neg=v<0&&(spec=='d'||spec=='i');unsigned long long u=neg?(unsigned long long)(-v):(unsigned long long)v;char b[24];int n=0;unsigned base=spec=='x'?16:10;do{unsigned d=u%base;b[n++]=char(d<10?'0'+d:'a'+d-10);u/=base;}while(u&&n<23);if(neg)labLogChar('-');while(n)labLogChar(b[--n]);continue;}
  labLogChar('%');if(spec)labLogChar(spec);
 }
 __builtin_va_end(ap);
}
static uint16_t framebuffer[128*112];
static void platformBeginPixels(){} static void platformEndPixels(){}
static void platformPixels(int x,int y,int w,int h,uint16_t*p){for(int j=0;j<h;++j)memcpy(framebuffer+(y+j)*128+x,p+j*w,w*2);}
struct LabRayEvent {int kind,x,y,z,t,value;};
static constexpr int LAB_RAY_TRACE_CAP=2*MAX_RAY_STEPS+4;
static LabRayEvent rayEvents[LAB_RAY_TRACE_CAP];
static int rayCount=0;static bool rayCapture=false;
static void labRayEvent(int k,int x,int y,int z,int t,int v){if(rayCapture&&rayCount<LAB_RAY_TRACE_CAP)rayEvents[rayCount++]={k,x,y,z,t,v};}
static int rayStepsUsed=0,rayHitAxis=0;
#define LAB_RAY_RESULT(s,a) do { if(rayCapture){rayStepsUsed=(s);rayHitAxis=(a);} } while(0)
#define LAB_RAY_EVENT(...) labRayEvent(__VA_ARGS__)
// Counters: 1/2/4/8 level visits, descents, material reads, completed exits, skip calls.
static uint16_t rayCounters[8];
static uint8_t rayTexturePal=0;
#define LAB_RAY_TEXTURE(pal) do {if(rayCapture)rayTexturePal=pal;} while(0)
// Instrument the actual Plane lanes / Vertical Sweep pending masks. This
// storage and all active instrumentation are browser-only.
struct NativeRay {uint16_t count[13],steps;int32_t t,dx,dy,dz,u,v;uint8_t block,axis;};
static NativeRay nativeRays[128*112];
static bool nativeActive=false;static int nativeIndex=0,nativeColumn=0;
static inline void labCount(int i){if(rayCapture)++rayCounters[i];else if(nativeActive)++nativeRays[nativeIndex].count[i];}
#define LAB_COUNT(i) labCount(i)
#define LAB_CUBE_EXIT(s,x,y,z,a,b,c) do {if((rayCapture||nativeActive) && (((x)&~((s)-1))!=((a)&~((s)-1)) || ((y)&~((s)-1))!=((b)&~((s)-1)) || ((z)&~((s)-1))!=((c)&~((s)-1)))) labCount(6);} while(0)
#define LAB_NATIVE_SELECT(x,y) do{if(nativeActive)nativeIndex=(y)*128+(x);}while(0)
#define LAB_NATIVE_STEPS(s) do{if(nativeActive)nativeRays[nativeIndex].steps=s;}while(0)
#define LAB_SWEEP_COLUMN(x) do{if(nativeActive)nativeColumn=x;}while(0)
static inline void labSweepWord(int word,uint32_t mask,int i,int n){if(!nativeActive)return;while(mask){int bit=__builtin_ctz(mask);mask&=mask-1;int y=word*32+bit;if(y>=112)continue;auto &r=nativeRays[y*128+nativeColumn];if(i<0)r.steps+=n;else r.count[i]+=n;}}
static inline void labSweepPending(const uint32_t *mask,int i,int n){if(nativeActive)for(int w=0;w<4;++w)labSweepWord(w,mask[w],i,n);}
#define LAB_SWEEP_PENDING(mask,i,n) labSweepPending(mask,i,n)
#define LAB_SWEEP_WORD(word,mask,i,n) labSweepWord(word,mask,i,n)
#define LAB_SWEEP_PIXEL(y,i,n) do{if(nativeActive)nativeRays[(y)*128+nativeColumn].count[i]+=n;}while(0)
static inline void labNativeHit(int x,int y,int b,int a,int dy,int t,int u,int v,int dx,int dz){if(!nativeActive)return;auto &r=nativeRays[y*128+x];r.block=b;r.axis=a;r.dy=dy;r.t=t;r.u=u;r.v=v;r.dx=dx;r.dz=dz;}
#define LAB_NATIVE_HIT(...) labNativeHit(__VA_ARGS__)
#define LAB_SWEEP_HIT(y,b,a,dy,t,u,v,dx,dz) labNativeHit(nativeColumn,y,b,a,dy,t,u,v,dx,dz)
// Capture one native slice during a full Vertical Sweep render. Shared
// events are credited to participating unresolved rays, not independent work.
static constexpr int SWEEP_TRACE_CAP=4096;
struct SweepTraceEvent {int kind,x,y,z,t,value,end;uint32_t mask;};
static SweepTraceEvent sweepTrace[128][SWEEP_TRACE_CAP];
static int sweepTraceN[128],sweepTraceDepth[128],sweepTraceInfo[128][8],sweepTraceOverflow[128];
static uint32_t diagnosticPixels[128*112];
static bool wireCapture=false;
static constexpr unsigned WIRE_COORD_BITS=9;
static constexpr unsigned WIRE_COORD_MASK=(1U<<WIRE_COORD_BITS)-1U;
static uint32_t voxelKey(int x,int y,int z){return 1u+(uint32_t(x)|(uint32_t(y)<<WIRE_COORD_BITS)|(uint32_t(z)<<(2*WIRE_COORD_BITS)));}
static int sweepTraceAxis=-1,sweepTraceIndex=0;
static int sweepTraceSlot(int y){return sweepTraceAxis==0?(y==sweepTraceIndex?nativeColumn:-1):sweepTraceAxis==1&&nativeColumn==sweepTraceIndex?y:-1;}
static void sweepTraceBegin(int ox,int oy,int oz,int dx,int dz,const int32_t* slopes){
 if(sweepTraceAxis<0 || (sweepTraceAxis==1&&nativeColumn!=sweepTraceIndex))return;
 const int first=sweepTraceAxis==0?sweepTraceIndex:0,last=sweepTraceAxis==0?first:111;
 for(int y=first;y<=last;++y){int i=sweepTraceSlot(y);auto &a=sweepTraceInfo[i];a[0]=ox;a[1]=oy;a[2]=oz;a[3]=dx;a[4]=slopes[y];a[5]=dz;}
}
static void sweepTraceEvent(const uint32_t* mask,int k,int x,int y,int z,int t,int v,int end,uint32_t bits){
 if(sweepTraceAxis<0 || (sweepTraceAxis==1&&nativeColumn!=sweepTraceIndex))return;
 const int first=sweepTraceAxis==0?sweepTraceIndex:0,last=sweepTraceAxis==0?first:111;
 for(int py=first;py<=last;++py){if(!(mask[py>>5]&(1U<<(py&31))))continue;int i=sweepTraceSlot(py);if(sweepTraceN[i]<SWEEP_TRACE_CAP)sweepTrace[i][sweepTraceN[i]++]={k,x,y,z,t,v,end,bits};else sweepTraceOverflow[i]=1;}
}
static void sweepTraceEnd(const uint32_t* mask,int t){
 if(sweepTraceAxis<0 || (sweepTraceAxis==1&&nativeColumn!=sweepTraceIndex))return;
 const int first=sweepTraceAxis==0?sweepTraceIndex:0,last=sweepTraceAxis==0?first:111;
 for(int y=first;y<=last;++y)if(mask[y>>5]&(1U<<(y&31)))sweepTraceDepth[sweepTraceSlot(y)]=t;
}
#define LAB_SWEEP_TRACE_BEGIN(...) sweepTraceBegin(__VA_ARGS__)
#define LAB_SWEEP_TRACE_EVENT(...) sweepTraceEvent(__VA_ARGS__)
#define LAB_SWEEP_TRACE_END(...) sweepTraceEnd(__VA_ARGS__)
static void sweepTraceWord(int word,uint32_t bits,int k,int x,int y,int z,int t,int v,int end,uint32_t occupancy){if(wireCapture && k==3){uint32_t b=bits;while(b){int py=word*32+__builtin_ctz(b);b&=b-1;if(py<112)diagnosticPixels[py*128+nativeColumn]=voxelKey(x,y,z);}}if(sweepTraceAxis<0)return;uint32_t mask[4]={};mask[word]=bits;sweepTraceEvent(mask,k,x,y,z,t,v,end,occupancy);}
static void sweepTraceEndWord(int word,uint32_t bits,int t){if(sweepTraceAxis<0)return;uint32_t mask[4]={};mask[word]=bits;sweepTraceEnd(mask,t);}
#define LAB_SWEEP_TRACE_WORD(...) sweepTraceWord(__VA_ARGS__)
#define LAB_SWEEP_TRACE_END_WORD(...) sweepTraceEndWord(__VA_ARGS__)
#define LAB_SWEEP_TRACE_COLUMN_ENABLED(x) (sweepTraceAxis!=1||(x)==sweepTraceIndex)
static int planeTraceAxis=-1,planeTraceIndex=0;
static int planeTraceSlot(int x,int y){return planeTraceAxis==0?(y==planeTraceIndex?x:-1):planeTraceAxis==1&&x==planeTraceIndex?y:-1;}
static void planeTraceRow(int y,int ox,int oy,int oz,int bx,int dy,int bz,int rx,int rz){
 if(planeTraceAxis<0)return;
 const int first=planeTraceAxis==1?planeTraceIndex:0,last=planeTraceAxis==1?first:127;
 for(int x=first;x<=last;++x){int i=planeTraceSlot(x,y);if(i<0)continue;auto &a=sweepTraceInfo[i];a[0]=ox;a[1]=oy;a[2]=oz;a[3]=bx+x*rx;a[4]=dy;a[5]=bz+x*rz;}
}
static void planeTraceEvent(int k,int x,int y,int z,int t,int v,int end,uint32_t bits){
 if(wireCapture && k==3)diagnosticPixels[nativeIndex]=voxelKey(x,y,z);
 if(planeTraceAxis<0)return;int i=planeTraceSlot(nativeIndex%128,nativeIndex/128);if(i<0)return;
 if(sweepTraceN[i]<SWEEP_TRACE_CAP)sweepTrace[i][sweepTraceN[i]++]={k,x,y,z,t,v,end,bits};else sweepTraceOverflow[i]=1;
}
static void planeTraceDepth(int t){if(planeTraceAxis<0)return;int i=planeTraceSlot(nativeIndex%128,nativeIndex/128);if(i>=0)sweepTraceDepth[i]=t;}
#define LAB_PLANE_TRACE_ROW(...) planeTraceRow(__VA_ARGS__)
#define LAB_PLANE_TRACE_EVENT(...) planeTraceEvent(__VA_ARGS__)
#define LAB_PLANE_TRACE_DEPTH(...) planeTraceDepth(__VA_ARGS__)
#include "../firmware/minespclone/src/core/engine.h"

// Per column: grid, summary, failure byte, the first-unknown bitmap and cone (V64cf: the three evicted-lately
// bitmaps moved to the load guard block below). The allocator may need both windows at once.
static constexpr size_t maxWindowColumns = MAX_COLS_XZ * MAX_COLS_XZ;
alignas(16) static unsigned char window_arena[2][
  maxWindowColumns * (sizeof(ChunkColumn)+sizeof(ResColumnSummary)+1)
  + ((maxWindowColumns * MAX_SUB_Y + 7) / 8) + (maxWindowColumns + 7) / 8];
// V64cf: Swap Guard / Prefetch Pause tables (residency.h resGuardSyncFor), one at a time: the old block is freed first.
alignas(16) static unsigned char guard_arena[2 * RES_FRESH_BYTES + 3 * ((maxWindowColumns * MAX_SUB_Y + 7) / 8)];
static bool guard_used;
static void *browserGuardAllocate(size_t n) {
  if (n > sizeof(guard_arena) || guard_used) return nullptr;
  guard_used = true; return guard_arena;
}
static void browserGuardFree(void *p) { if (p == guard_arena) guard_used = false; }
static bool window_used[2];
static void *browserWindowAllocate(size_t n) {
  if(n>sizeof(window_arena[0])) return nullptr;
  for(int i=0;i<2;++i) if(!window_used[i]) {window_used[i]=true;return window_arena[i];}
  return nullptr;
}
static void browserWindowFree(void *p) {
  for(int i=0;i<2;++i) if(p==window_arena[i]) {window_used[i]=false;return;}
}
static void saveConfig(){}
static float fromBits(uint32_t u){float f;memcpy(&f,&u,4);return f;}
extern "C" {
static bool labSpaceWasDown=false;
static bool labHaveSpacePress=false;
static uint32_t labLastSpacePressMs=0;
void labInit(){setDefaultConfig();generatorVersion=8;initTexturesAndPalette();fs_ready=true;labSpaceWasDown=false;labHaveSpacePress=false;labLastSpacePressMs=0;}
static uint8_t nextPreset=0;
static uint8_t nextHeight=32;
int labActiveWorldHeight(){return active_world_h;}
int labSetWorldHeight(int h){if(!validWorldHeight(h))return 0;nextHeight=(uint8_t)h;return 1;}
static uint32_t nextSeed=0;
static uint8_t nextGenerator=8;
int labSeed(uint32_t s,int v){if(v<0||v>CURRENT_GENERATOR)return 0;nextSeed=v?s:0;nextGenerator=v;return 1;}
uint32_t labWorldSeed(){return worldSeed;}
int labGenerator(){return generatorVersion;}
int labActivePreset(){return cfg.world_preset;}
int labScene(int fresh){if(fresh){if(!validPresetVersion(nextPreset,nextGenerator))return 0;cfg.world_h=nextHeight;while(!worldWindowBytes(cfg.cols_xz,nextHeight)&&cfg.cols_xz>4)--cfg.cols_xz;applyWorldPreset(nextPreset);worldSeed=nextSeed;generatorVersion=nextGenerator;if(!initNewWorld())return 0;}else {cfg.world_slot=nextHeight==32?0:3;if(!continueSavedWorld(true))return 0;}labSpaceWasDown=false;labHaveSpacePress=false;labLastSpacePressMs=0;return 1;}
int labPlayerMode(){return (player.noclip?1:0)|(player.freefly?2:0);}
void labSetPlayerMode(int flags){player.noclip=(flags&1)!=0;player.freefly=(flags&2)!=0;if(!player.freefly){player.vy=0.0f;player.on_ground=false;}}
int labPreset(int p){if(p<0||p>=PRESET_COUNT)return 0;nextPreset=p;return 1;}
uint32_t labRender(int mode,int width,int pairs){if(mode<0||mode>4||(mode==4&&width!=16)||!validPlaneWidth(width)||pairs<1||pairs>100)return 0;renderer_mode=mode;vertical_sweep=mode==1;plane_width=width;if(mode>=2&&!preparePlaneLanes(width))return 0;memset(framebuffer,0,sizeof(framebuffer));memset(&prof,0,sizeof(prof));memset(cubeHistogram,0,sizeof(cubeHistogram));lcd_interlace_phase=0;g_bench.active=true;g_bench.warmup=false;for(int j=0;j<pairs*(cfg.interlaced_lcd?2:1);++j)engineRenderViewport();g_bench.active=false;uint32_t h=2166136261u;for(auto v:framebuffer){h=(h^uint8_t(v))*16777619u;h=(h^uint8_t(v>>8))*16777619u;}return h;}
uint16_t* labPixels(){return framebuffer;}
unsigned* labProfile(){return (unsigned*)&prof;}
unsigned* labHistogram(){return &cubeHistogram[0][0];}
}
// Procedural map inspection never modifies the resident world or camera.
static uint8_t mapPreset=0;
static int mapGround=-1,mapWater=-1;
static uint8_t mapHeight=32;
extern "C" int labMapHeight(int h){if(!validWorldHeight(h))return 0;mapHeight=(uint8_t)h;return 1;}
static void applyMapPreset(){cfg.world_h=mapHeight;applyWorldPreset(mapPreset);if(mapGround>=0)cfg.base_ground=mapGround;if(mapWater>=0)cfg.water_level=mapWater;}
static uint32_t mapSeed=0;
static uint8_t mapGenerator=8;
extern "C" int labMapSeed(uint32_t s,int v){if(v<0||v>CURRENT_GENERATOR)return 0;mapSeed=v?s:0;mapGenerator=v;return 1;}
extern "C" int labMapPreset(int p){if(p<0||p>=PRESET_COUNT)return 0;mapPreset=p;mapGround=mapWater=-1;return 1;}
extern "C" int labMapConfig(int ground,int water){if(ground<3||ground>26||water<0||water>27)return 0;mapGround=ground;mapWater=water;return 1;}
static uint32_t mapStats[25];
static uint8_t mapRaw[256], mapEncoded[260];
extern "C" uint32_t* labChunk(int x,int y,int z){
 if(!validPresetVersion(mapPreset,mapGenerator))return nullptr;
 if(x < -100000 || x > 100000 || z < -100000 || z > 100000 || y<0 || y>=mapHeight/8)return nullptr;
 EngineConfig previous=cfg;uint32_t oldSeed=worldSeed;uint8_t oldGen=generatorVersion;applyMapPreset();worldSeed=mapSeed;generatorVersion=mapGenerator;
 RawSubChunk sc={}; uint32_t t=platformMicros();
 generateSubchunk(x*8,z*8,y,mapHeight,[&](int a,int b,int c,uint8_t v){subchunkSetVoxelRaw(&sc,a,b&7,c,v);return true;},[&](int a,int b,int c){return subchunkGetVoxel(&sc,a,b&7,c);});
 cfg=previous;worldSeed=oldSeed;generatorVersion=oldGen;mapStats[0]=platformMicros()-t;t=platformMicros();unsigned n=voxelcodec::encode(sc.voxels,mapEncoded);mapStats[1]=platformMicros()-t;mapStats[2]=n;unsigned counts[3];t=platformMicros();bool ok=voxelcodec::decode(mapEncoded,n,mapRaw,counts);mapStats[3]=platformMicros()-t;mapStats[4]=ok;for(unsigned i=0;i<256;i++)if(mapRaw[i]!=sc.voxels[i])mapStats[4]=0;for(int i=0;i<3;i++)mapStats[5+i]=counts[i];for(int i=0;i<16;i++)mapStats[8+i]=0;for(unsigned i=0;i<512;i++)++mapStats[8+voxelcodec::get(mapRaw,i)];return mapStats;
}
extern "C" uint8_t* labChunkEncoded(){return mapEncoded;}
extern "C" uint8_t* labChunkPixels(){return mapRaw;}
// Browser interchange adapter: use the current storage/codec implementation,
// but do not expose its binary layout as part of the portable scene format.
extern "C" int labStoredChunk(int x,int y,int z){
 if(x < -100000 || x > 100000 || z < -100000 || z > 100000 || y<0 || y>=mapHeight/8)return -1;
 char p[64],d[64];regionstore::path(p,sizeof(p),mapHeight==32?0:3,x,z,y);regionstore::variant(d,p,"_dirty.r55");
 regionstore::Record r;int state=regionstore::latest(p,d,regionstore::key(x,y,z),r);
 if(state==1&&!regionstore::decode(r,mapRaw))return -1;return state;
}
extern "C" uint32_t* labAnalyzeRaw(){
 uint32_t t=platformMicros();unsigned n=voxelcodec::encode(mapRaw,mapEncoded);mapStats[0]=0;mapStats[1]=platformMicros()-t;mapStats[2]=n;
 uint8_t check[256];unsigned counts[3];t=platformMicros();bool ok=voxelcodec::decode(mapEncoded,n,check,counts);mapStats[3]=platformMicros()-t;mapStats[4]=ok;
 for(unsigned i=0;i<256;i++)if(check[i]!=mapRaw[i])mapStats[4]=0;
 for(int i=0;i<3;i++)mapStats[5+i]=counts[i];for(int i=0;i<16;i++)mapStats[8+i]=0;
 for(unsigned i=0;i<512;i++)++mapStats[8+voxelcodec::get(mapRaw,i)];return mapStats;
}


extern "C" int labStorageTest(int stage){
 const char* p="/w0/region-test.r55";uint8_t a[256],b[256];memset(a,0x55,256);
 if(stage==0){if(!regionstore::append(p,7,a)||!regionstore::append(p,8,a)||!regionstore::append(p,7,nullptr)||!regionstore::compact(p))return 0;}
 if(regionstore::scan(p,7,b)!=1)return 0;for(unsigned i=0;i<256;++i)if(b[i])return 0;
 if(regionstore::scan(p,8,b)!=1)return 0;for(unsigned i=0;i<256;++i)if(a[i]!=b[i])return 0;return 1;
}

extern "C" int labMapField(int field,int x,int z){uint32_t os=worldSeed;uint8_t og=generatorVersion;worldSeed=mapSeed;generatorVersion=mapGenerator;EngineConfig prev=cfg;applyMapPreset();int v=field==0?treeDensity(x,z):field==1?temperature(x,z):field==2?moisture(x,z):field==3?ruggedness(x,z):field==4?continentalness(x,z):field==5?(terrainHeight(x,z)<generatorWaterLevel()?3:climateAt(x,z,terrainHeight(x,z))):field==6?riverAvailability(x,z)-128:field==7?beachSuitability(x,z):field==8?shoreType(x,z,terrainHeight(x,z),climateAt(x,z,terrainHeight(x,z))):field==9?desertSuitability(x,z):field==10?coastInfluence(x,z)-128:field==11?terrainHeight(x,z):field==12?riverDistance(x,z):field==13?noise2(x,z,48,fieldSeed(1003)):field==14?noise2(x,z,96,fieldSeed(101)):0;cfg=prev;worldSeed=os;generatorVersion=og;return v;}
extern "C" int labVolumeField(int field,int x,int y,int z){uint32_t os=worldSeed;uint8_t og=generatorVersion;EngineConfig prev=cfg;worldSeed=mapSeed;generatorVersion=mapGenerator;applyMapPreset();int h=terrainHeight(x,z);int cave=-1;if(field==2&&generatorVersion>=10&&y>=0&&y<mapHeight){const auto pool=terrainLavaChamber(noiseCell(x,8)*8,noiseCell(z,8)*8,(y/8)*8,(y/8)*8+7);cave=terrainLavaMaterial(pool,x,y,z);}int v=field==0?noise3(x,y,z,12,fieldSeed(801)):field==1?noise3(x,y,z,8,fieldSeed(902)):field==2?(cave>=0?int(cave==BLOCK_AIR):int(terrainCave(x,y,z,h))):field==3?h:0;cfg=prev;worldSeed=os;generatorVersion=og;return v;}
extern "C" int labRiverDistance(int x,int z){uint32_t oldSeed=worldSeed;uint8_t oldGen=generatorVersion;worldSeed=mapSeed;generatorVersion=mapGenerator;int d=riverDistance(x,z);worldSeed=oldSeed;generatorVersion=oldGen;return d;}

// Trace exactly the HDDA render path for a single screen pixel.
static int rayInfo[8];
static bool diagnosticBatch=false;
extern "C" int* labRayInfo(){return rayInfo;}
extern "C" uint16_t* labRayCounters(){return rayCounters;}
extern "C" LabRayEvent* labRayEvents(){return rayEvents;}
extern "C" int labTraceRay(int px,int py){
 if(px<0||px>=SCREEN_W||py<0||py>=VIEW_H||!subchunk_pool)return 0;
 const auto prev=renderer_mode;renderer_mode=0;if(!diagnosticBatch)rebuildRenderYBounds();
 const float cp=cosf(player.pitch),sp=sinf(player.pitch),cy=cosf(player.yaw),sy=sinf(player.yaw),f=cfg.fov_pct*.01f,aspect=(float)SCREEN_W/VIEW_H;
 const int32_t ox=(int32_t)(player.x*FP_ONE),oy=(int32_t)((player.y+1.62f)*FP_ONE),oz=(int32_t)(player.z*FP_ONE);
 const int nx=px-SCREEN_W/2,ny=VIEW_H/2-py;
 const int32_t dx=(int32_t)(cp*cy*65536.f)+nx*(int32_t)((-sy*f*aspect*2.f/SCREEN_W)*65536.f)+ny*(int32_t)((-sp*cy*f*2.f/VIEW_H)*65536.f);
 const int32_t dy=(int32_t)(sp*65536.f)+ny*(int32_t)((cp*f*2.f/VIEW_H)*65536.f);
 const int32_t dz=(int32_t)(cp*sy*65536.f)+nx*(int32_t)((cy*f*aspect*2.f/SCREEN_W)*65536.f)+ny*(int32_t)((-sp*sy*f*2.f/VIEW_H)*65536.f);
 rayInfo[0]=ox;rayInfo[1]=oy;rayInfo[2]=oz;rayInfo[3]=dx;rayInfo[4]=dy;rayInfo[5]=dz;
 const int step=dy>=0?1:-1;const unsigned ad=dy>=0?dy:-dy;
 const int32_t delta=rayAxisDelta(ad,true),frac=oy&(FP_ONE-1),init=rayAxisStart(step>0?FP_ONE-frac:frac,delta,ad);
 memset(rayCounters,0,sizeof(rayCounters));rayCount=0;rayStepsUsed=0;rayHitAxis=0;rayCapture=true;
 cloudFrameSetup();cloud_row_t=cloudsActive()&&delta!=0x07ffffffL&&delta!=INT32_MAX?cloudRayT(oy,dy,(uint32_t)delta,20):0;   // V63hr: same clouds as the frame row
 rayInfo[6]=cfg.fog_enabled?traceRaySpecialized<true>(ox,oy,oz,dx,dy,dz,step,delta,init,cfg.max_ray_steps,nullptr):traceRaySpecialized<false>(ox,oy,oz,dx,dy,dz,step,delta,init,cfg.max_ray_steps,nullptr);
 rayCapture=false;cloud_row_t=0;rayInfo[7]=rayStepsUsed;renderer_mode=prev;return rayCount;
}

// Browser playground: use the same collision, streaming and block-edit code as firmware.
extern "C" void labStepAnalog(float dt, float yaw, float pitch, int keys, int actions, float forward, float strafe){
 if(!subchunk_pool)return;
 if(dt<0)dt=0;if(dt>0.1f)dt=0.1f;
 player.auto_demo=false;player.yaw+=yaw;player.pitch+=pitch;
 if(player.yaw>6.2831853f||player.yaw<-6.2831853f)player.yaw-=floorf(player.yaw/6.2831853f)*6.2831853f;
 const uint32_t now=hostMicros()/1000U;
 const bool spaceDown=(keys&16)!=0;
 bool spaceToggled=false;
 if(spaceDown&&!labSpaceWasDown){
  if(labHaveSpacePress&&(uint32_t)(now-labLastSpacePressMs)<=350U){
   player.freefly=!player.freefly;player.vy=0.0f;player.on_ground=false;
   spaceToggled=true;labHaveSpacePress=false;
  }else{labLastSpacePressMs=now;labHaveSpacePress=true;}
 }
 labSpaceWasDown=spaceDown;
 vertical_sweep=false; // use the same true-pitch target as HDDA
 int n=dt>0.025f?4:1;
 // Bit 32 keeps its existing Shift/sneak/fly-down behavior. Bit 64 is
 // forward double-tap sprint only and must never descend in free-fly.
 const bool forwardSprint = (keys&64) && forward>0.0f;
 const bool sprintOrDescend = (keys&32) || (!player.freefly && forwardSprint);
 for(int i=0;i<n;i++)engineStepPhysics(dt/n,now,forward,strafe,sprintOrDescend,(keys&16)&&!spaceToggled,i==0&&(actions&1),i==0&&(actions&2),forwardSprint);
 if((actions&4)&&player.target.hit&&player.target.block_id>0&&player.target.block_id<BLOCK_COUNT)player.selected_block=player.target.block_id;
}
extern "C" void labStep(float dt,float yaw,float pitch,int keys,int actions){labStepAnalog(dt,yaw,pitch,keys,actions,float(bool(keys&1))-float(bool(keys&2)),float(bool(keys&8))-float(bool(keys&4)));}
static char labCommandInput[96];
extern "C" char* labCommandBuffer(){return labCommandInput;}
extern "C" int labCommandPathCount(){return (int)worldCommandPathCount;}
extern "C" const char* labCommandPath(int i){return i>=0&&(unsigned)i<worldCommandPathCount?worldCommandPaths[i]:nullptr;}
extern "C" int labCommandRun(){
 if(!subchunk_pool)return 0;char line[96];strncpy(line,labCommandInput,sizeof(line)-1);line[sizeof(line)-1]=0;
 worldHandleConsoleCommand(line);return 1;
}
extern "C" const char* labConsoleRead(){return labConsoleLog;}
extern "C" void labConsoleClear(){labConsoleLogLen=0;labConsoleLog[0]=0;}
extern "C" int labBlock(int id){if(id>0&&id<BLOCK_COUNT)player.selected_block=id;return player.selected_block;}

// Resize without deleting the world or losing the global camera position.
extern "C" int labLimits(int steps,int slots,int cols){
 if(steps<1||steps>MAX_RAY_STEPS||slots<16||slots>MAX_POOL_SLOTS||cols<4||cols>MAX_COLS_XZ||!subchunk_pool||!worldWindowBytes(cols,active_world_h))return 0;
 if(cols!=active_cols_xz||slots!=browserPoolSlots){
   if(!saveFullWorldStateToFlash())return 0;
   const int dx=((int)floorf(player.x)/8-cols/2)*8,dz=((int)floorf(player.z)/8-cols/2)*8;
   stream_offset_x+=dx;stream_offset_z+=dz;player.x-=dx;player.z-=dz;
   ring_origin_cx=ring_origin_cz=0;cfg.cols_xz=cols;browserPoolSlots=slots;
   resetPoolAndGrid();
   if(!subchunk_pool||!active_pool_slots)return 0;
   // A wide window scans up to 260,100 cells per load. Leave the rest to live streaming.
   if(active_cols_xz>63) update3DChunkStreaming(32, "lab-resize", 12000);
   else update3DChunkStreaming(active_cols_xz*active_cols_xz*active_sub_y);
 }
 cfg.max_ray_steps=steps;return 1;
}
extern "C" int labLimitInfo(int field){return field==0?cfg.max_ray_steps:field==1?browserPoolSlots:field==2?active_cols_xz:field==3?active_pool_slots:field==4?active_pool_slots-poolFreeCount():0;}

// V63gv chunk inspector snapshot for renderlab.html (web/chunk_inspector.js).
// labChunkInspect() fills and returns a 16-word header; labChunkInspectCells() returns one uint16 per
// window subchunk, index (cz*cols+cx)*subY+sy in window-local chunk coords (the ones player.x>>3 uses).
// Header: 0 layout version (1), 1 cols, 2 subY, 3 pool slots, 4 pool used, 5/6 stream offset x/z (voxels),
//   7 failed subchunks, 8 streamer frozen, 9..13 player x,y,z,yaw,pitch (float bits), 14 freefly, 15 reserved.
// Cell bits: 0-1 SubChunkResidency, 2 dirty (unsaved edit), 3 last load failed (slow retry lane),
//   4 column held as a failed save victim, 5 resident nonempty data, 6 extended slab, 7 reserved,
//   8 V64b: rays met this unloaded subchunk first in the last frame (R3 loads these first);
//   9 binary half, 10 inline slab; 11-15 reserved.
static int32_t chunkInspectHeader[16];
// RAM snapshot for the same frame as labChunkInspect. All sizes are bytes,
// except the two actual resident data counts. Fixed globals, stack and spare
// arenas are covered by the JS-side WASM linear memory total, not by these fields.
struct ChunkInspectRam {
 uint32_t poolAllocated, poolOccupied, windowMetadata, otherAllocations;
 uint32_t compact, extended, compactBytes, extendedBytes;
 uint32_t binary, binaryBytes, unitCapacity, unitUsed, freePairs, inlineCount;
};
static_assert(sizeof(ChunkInspectRam)==14*sizeof(uint32_t),"chunk RAM snapshot layout");
static ChunkInspectRam chunkInspectRam;
extern "C" const ChunkInspectRam* labChunkInspectRam(){return &chunkInspectRam;}
extern "C" int labChunkInspectRamWords(){return sizeof(ChunkInspectRam)/sizeof(uint32_t);}
static uint16_t chunkInspectCells[MAX_COLS_XZ*MAX_COLS_XZ*MAX_SUB_Y];
static uint16_t chunkInspectCell(int cx,int sy,int cz){
 const ChunkColumn &col=getRingColumn(cx,cz);
 uint16_t v=(uint16_t)chunkSubChunkResidency(col,sy);
 if(chunkDirty(col,sy))v|=1U<<2;
 const uint8_t fail=chunkFailByte(cx,cz,sy);
 if((fail>>chunkLocal(sy))&1U)v|=1U<<3;
 if(chunkFailByte(cx,cz)&FAILBIT_VICTIM)v|=1U<<4;
 if(chunkNonempty(col,sy)){
  v|=1U<<5;
  if(chunkSubChunkResidency(col,sy)==SUBCHUNK_RESIDENT_DATA){
   if(chunkInline(col,sy))v|=1U<<10;
   else if(chunkBinaryTag(col,sy))v|=1U<<9;
   else if(chunkExtended(col,sy))v|=1U<<6;
  }
 }
 if(resFirstUnknownAt(cx,cz,sy))v|=1U<<8;   // V64b (R1): a ray met this unloaded subchunk first last frame
 return v;
}
extern "C" uint16_t* labChunkInspectCells(){return chunkInspectCells;}
// V63he: the blocks of one window subchunk for the inspector's Blocks view, 512 block ids at
// index (y*8+z)*8+x, or null when the subchunk is not resident with data (same rule as worldGetVoxel).
static uint8_t chunkInspectVoxels[512];
extern "C" uint8_t* labChunkVoxels(int cx,int sy,int cz){
 if(!subchunk_pool||(unsigned)cx>=(unsigned)active_cols_xz||(unsigned)cz>=(unsigned)active_cols_xz||(unsigned)sy>=(unsigned)active_sub_y)return nullptr;
 const ChunkColumn &col=getRingColumn(cx,cz);
 if(chunkSubChunkResidency(col,sy)!=SUBCHUNK_RESIDENT_DATA||chunkNonempty(col,sy)==0)return nullptr;
 for(int y=0;y<8;++y)for(int z=0;z<8;++z)for(int x=0;x<8;++x)chunkInspectVoxels[(y*8+z)*8+x]=chunkVoxel(col,sy,x,y,z);
 return chunkInspectVoxels;
}
extern "C" int32_t* labChunkInspect(){
 int32_t *h=chunkInspectHeader;memset(h,0,sizeof(chunkInspectHeader));h[0]=1;
 chunkInspectRam={};
 if(!subchunk_pool)return h;
 h[1]=active_cols_xz;h[2]=active_sub_y;h[3]=active_pool_slots;h[4]=active_pool_slots-poolFreeCount();
 h[5]=stream_offset_x;h[6]=stream_offset_z;h[7]=g_world_retry.fail_count;h[8]=world_chunks_frozen?1:0;
 const float f[5]={player.x,player.y,player.z,player.yaw,player.pitch};memcpy(h+9,f,sizeof f);h[14]=player.freefly?1:0;h[15]=poolSplitSlots();   // V64at: slots split into half slots (high planes)
 auto &ram=chunkInspectRam;
 ram.poolAllocated=allocated_pool_capacity*sizeof(SubChunk);
 ram.poolOccupied=(h[4]-h[15])*sizeof(SubChunk)+pool_halves_used*POOL_HALF_BYTES;
 ram.windowMetadata=worldWindowBytes(world_window_capacity,active_world_h);
 size_t arenaLive=0;
 for(size_t n:used) arenaLive+=n;
 for(size_t n:small_used) arenaLive+=n;
 ram.otherAllocations=arenaLive-ram.poolAllocated+res_guard_bytes;   // V64cf: load guard tables (own arena)
 ram.compactBytes=sizeof(SubChunk);
 ram.extendedBytes=sizeof(SubChunk)+POOL_HALF_BYTES;
 ram.binaryBytes=POOL_HALF_BYTES;ram.unitCapacity=2*active_pool_slots;
 ram.unitUsed=ram.unitCapacity-poolFreeHalves();ram.freePairs=poolFreeCount();
 for(int cz=0;cz<active_cols_xz;++cz)for(int cx=0;cx<active_cols_xz;++cx)for(int sy=0;sy<active_sub_y;++sy){
  const uint16_t flags=chunkInspectCell(cx,sy,cz);
  chunkInspectCells[(cz*active_cols_xz+cx)*active_sub_y+sy]=flags;
  if((flags&3)==SUBCHUNK_RESIDENT_DATA && (flags&(1U<<5))){
   if(flags&(1U<<10)) ++ram.inlineCount;
   else if(flags&(1U<<9)) ++ram.binary;
   else if(flags&(1U<<6)) ++ram.extended;
   else ++ram.compact;
  }
 }
 return h;
}

extern "C" int labRenderOptions(int fov,int fog,int crosshair,int interlace){if(fov<56||fov>96)return 0;cfg.fov_pct=fov;cfg.fog_enabled=fog!=0;cfg.show_crosshair=crosshair!=0;cfg.interlaced_lcd=interlace!=0;return 1;}
extern "C" int labRenderOption(int field){return field==0?cfg.fov_pct:field==1?cfg.fog_enabled:field==2?cfg.show_crosshair:field==3?cfg.interlaced_lcd:0;}
// Browser-only comparison controls; no EEPROM or firmware settings changed.
extern "C" int labHSweepCache(int mode){if(mode>=0&&mode<=2)hsSetHostCacheMode(unsigned(mode));return hsHostCacheMode;}
extern "C" int labPlaneCache(int mode){
 if(mode>=0&&mode<=2&&planeHostCacheMode!=mode){
  planeHostCacheMode=(uint8_t)mode;
  // Starting a comparison mode cold keeps proof history from another run out.
  memset(planeEdgeHistory.proofRevision,0,sizeof(planeEdgeHistory.proofRevision));
  memset(planeEdgeHistory.blockRevision,0,sizeof(planeEdgeHistory.blockRevision));
 }
 return planeHostCacheMode;
}
extern "C" int labSkyNight(int mode){if(mode==0||mode==1)setSkyNight(mode!=0);return sky_night_mode;}
extern "C" int labSkyClouds(int mode){if(mode>=0&&mode<CLOUD_MODE_COUNT)sky_cloud_mode=(uint8_t)mode;return sky_cloud_mode;}   // V63hr: 0 Off, 1 Fast, 2 Fancy; <0 only reads
// V64i: chunk loading switches for the Chunk inspector. Bit 0 Unknown chunks Fog, bit 1 Load order View, bits 2..9
// res_features (RES_F_DEMAND..RES_F_BURIED), bit 10 binary pool, bit 11 inline slabs. mask < 0 only reads.
extern "C" int labResFeatures(int mask){
 if(mask>=0){
  unknown_fog=(uint8_t)(mask&1);stream_order_view=(uint8_t)((mask>>1)&1);res_features=(uint8_t)((mask>>2)&RES_F_ALL);
  world_binary_pool_enabled=((mask>>10)&1)!=0;world_inline_pool_enabled=((mask>>11)&1)!=0;
 }
 return (unknown_fog&1)|((stream_order_view&1)<<1)|((res_features&RES_F_ALL)<<2)
  |((world_binary_pool_enabled?1:0)<<10)|((world_inline_pool_enabled?1:0)<<11);
}
extern "C" int labSaveScene(){return subchunk_pool && saveFullWorldStateToFlash();}

extern "C" int labSweepTraceSlice(int axis,int index,int width){
 if(!validPlaneWidth(width))width=32; const int oldWidth=plane_width;
 if(axis<0||axis>1||index<0||index>=(axis==0?112:128)||!subchunk_pool)return 0;
 memset(sweepTraceN,0,sizeof(sweepTraceN));memset(sweepTraceDepth,0,sizeof(sweepTraceDepth));memset(sweepTraceInfo,0,sizeof(sweepTraceInfo));memset(sweepTraceOverflow,0,sizeof(sweepTraceOverflow));
 memset(nativeRays,0,sizeof(nativeRays));sweepTraceAxis=axis;sweepTraceIndex=index;nativeActive=true;
 // Same renderVerticalSweep entry point and quantized directions as the normal renderer.
 // A full (non-interlaced) trace visits each required column once; X needs only one.
 const bool interlace=cfg.interlaced_lcd;cfg.interlaced_lcd=false;plane_width=width;
 renderVerticalSweep((int32_t)(player.x*FP_ONE),(int32_t)((player.y+1.62f)*FP_ONE),(int32_t)(player.z*FP_ONE),cosf(player.yaw),sinf(player.yaw),player.pitch,cfg.fov_pct*.01f,(float)SCREEN_W/VIEW_H);
 cfg.interlaced_lcd=interlace;plane_width=oldWidth;nativeActive=false;sweepTraceAxis=-1;for(int i=0;i<(axis==0?128:112);++i)sweepTraceInfo[i][6]=active_world_h;return axis==0?128:112;
}
extern "C" int labPlaneTraceSlice(int axis,int index,int width){
 const int target=width<0?3:2; if(width<0)width=-width; const int oldMode=renderer_mode; renderer_mode=target;
 if(axis<0||axis>1||index<0||index>=(axis==0?112:128)||!subchunk_pool||!validPlaneWidth(width)||!preparePlaneLanes(width)){renderer_mode=oldMode;return 0;}
 memset(sweepTraceN,0,sizeof(sweepTraceN));memset(sweepTraceDepth,0,sizeof(sweepTraceDepth));memset(sweepTraceInfo,0,sizeof(sweepTraceInfo));memset(sweepTraceOverflow,0,sizeof(sweepTraceOverflow));memset(nativeRays,0,sizeof(nativeRays));
 const int oldWidth=plane_width,oldPhase=lcd_interlace_phase;const bool oldSweep=vertical_sweep,interlace=cfg.interlaced_lcd;
 planeTraceAxis=axis;planeTraceIndex=index;nativeActive=true;renderer_mode=target;plane_width=width;lcd_interlace_phase=0;
 engineRenderViewport();if(interlace)engineRenderViewport();
 nativeActive=false;planeTraceAxis=-1;renderer_mode=oldMode;plane_width=oldWidth;vertical_sweep=oldSweep;cfg.interlaced_lcd=interlace;lcd_interlace_phase=oldPhase;
 // Restore the lane allocation if the previous renderer was Plane.
 if(oldMode>=2)preparePlaneLanes(oldWidth);
 for(int i=0;i<(axis==0?128:112);++i)sweepTraceInfo[i][6]=active_world_h;return axis==0?128:112;
}
extern "C" int* labSweepTraceInfo(int i){return i>=0&&i<128?sweepTraceInfo[i]:nullptr;}
extern "C" SweepTraceEvent* labSweepTraceEvents(int i){return i>=0&&i<128?sweepTrace[i]:nullptr;}
extern "C" int labSweepTraceCount(int i){return i>=0&&i<128?sweepTraceN[i]:0;}
extern "C" int labSweepTraceDepth(int i){return i>=0&&i<128?sweepTraceDepth[i]:0;}
extern "C" int labSweepTraceOverflow(int i){return i>=0&&i<128?sweepTraceOverflow[i]:0;}
extern "C" uint16_t* labSweepTraceCounters(int x,int y){return x>=0&&x<128&&y>=0&&y<112?nativeRays[y*128+x].count:nullptr;}
extern "C" int labSweepTraceSteps(int x,int y){return x>=0&&x<128&&y>=0&&y<112?nativeRays[y*128+x].steps:0;}

// Browser-only diagnostic output, independent of the selected gameplay renderer.
extern "C" int labTexture(int id,int i){if(id<=0||id>=BLOCK_COUNT||i<0||i>=256)return 0;const auto &c=base_rgb[platformReadByte(tex_atlas.ptr(id,i))];return rgb565((unsigned(c[0])*255)>>8,(unsigned(c[1])*255)>>8,(unsigned(c[2])*255)>>8);}

static uint16_t metricPixels[128*112];
static uint16_t visitRGBCounts[128*112][4];
extern "C" uint16_t* labVisitRGBCounts(){return &visitRGBCounts[0][0];}
// RGBA bytes in WASM little-endian memory, alpha always opaque.
static uint32_t rgba(int r,int g,int b){return 0xff000000u | unsigned(r) | (unsigned(g)<<8) | (unsigned(b)<<16);}
static unsigned red8(uint32_t p){return p&255;}
static unsigned green8(uint32_t p){return (p>>8)&255;}
static unsigned blue8(uint32_t p){return (p>>16)&255;}
static uint32_t palette888(int pal){const auto &c=base_rgb[pal];return rgba(c[0],c[1],c[2]);}
static uint32_t sky888(int slope){if(!sky_night_mode)return palette888(slope>7500?24:25);const uint16_t c=nightSkyColor(slope);return rgba((c>>11)*255/31,((c>>5)&63)*255/63,(c&31)*255/31);}
static uint32_t fog888(uint32_t c,int t,int slope){
 const int end=cfg.max_ray_steps?cfg.max_ray_steps:1,start=end>>2,d=t>>FP_SHIFT;
 if(d<=start)return c;const uint32_t sky=sky888(slope);if(d>=end)return sky;
 const unsigned a=unsigned(d-start)*8/unsigned(end-start),b=8-a;
 return rgba((red8(c)*b+red8(sky)*a+4)>>3,(green8(c)*b+green8(sky)*a+4)>>3,(blue8(c)*b+blue8(sky)*a+4)>>3);
}
static uint32_t metricSummary[4], metricHistogram[32];
extern "C" uint16_t* labMetricPixels(){return metricPixels;}
extern "C" uint32_t* labMetricSummary(){return metricSummary;}
extern "C" uint32_t* labMetricHistogram(){return metricHistogram;}
static int metricFor(int mode,unsigned steps,const uint16_t *s){switch(mode){
case 8:return steps;case 9:return s[1]+s[2]+s[3];case 10:return s[3];case 11:return s[2];case 12:return s[1];case 13:return s[0];case 14:return s[5];case 15:return s[6];case 16:return s[0]+2*s[1]+3*s[2]+4*s[3]+2*s[4]+2*s[5]+s[6];case 17:return s[4];case 18:return s[0]+s[1]+s[2]+s[3];case 19:return s[7];case 20:return s[8];case 21:return s[9];case 22:return s[10];case 23:return s[11];case 24:return s[12];default:return 0;}}
static int metricValue(int mode){return metricFor(mode,rayStepsUsed,rayCounters);}


// V63hi: the render lab Chunk inspector's block colours (map.html's palette), one per 4-bit block id.
static const uint8_t diagnosticColors[16][3]={{23,43,69},{67,71,78},{129,134,139},{151,108,69},{113,165,77},{215,195,140},{67,140,194},{150,100,49},{78,139,67},{162,162,162},{189,149,100},{232,95,15},{238,247,255},{163,216,238},{196,230,232},{52,110,70}};   // V63hk: 14 glass, 15 cactus
static uint32_t heatColor(float u){
 if(u<0)u=0;if(u>1)u=1;float a=u*4;int j=(int)a;float f=a-j;static const uint8_t heat[5][3]={{30,70,255},{0,220,255},{30,220,70},{255,220,0},{255,40,20}};if(j>=4){j=3;f=1;}return rgba(heat[j][0]+f*(heat[j+1][0]-heat[j][0]),heat[j][1]+f*(heat[j+1][1]-heat[j][1]),heat[j][2]+f*(heat[j+1][2]-heat[j][2]));
}
static uint32_t diagnosticShade(int block,int axis,int dirY,int t,bool shaded){
 const auto &c=diagnosticColors[block&15];int shade=axis==1?(dirY<0?0:3):axis==0?1:2;
 // Face shades as in the Chunk inspector: top 1, X side .78, Z side .9, bottom .55 (per mille, rounded).
 const int mul[4]={1000,780,900,550};int m=shaded?mul[shade]:1000;uint32_t color=rgba((c[0]*m+500)/1000,(c[1]*m+500)/1000,(c[2]*m+500)/1000);return cfg.fog_enabled?fog888(color,t,dirY):color;
}
static uint32_t diagnosticFlatTexture(int pal,int t,int dy){uint32_t c=palette888(pal);return cfg.fog_enabled?fog888(c,t,dy):c;}
// Cache a representative material for each aligned occupied cube in this frame.
struct DiagnosticCube {int key;uint8_t block;};
static DiagnosticCube diagnosticCache[8192];
static int representative(int x,int y,int z,int s){
 x=x&~(s-1);y=y&~(s-1);z=z&~(s-1);
 if(x<0||y<0||z<0||x>=active_world_w||y>=active_world_h||z>=active_world_d)return 0;
 int key=1+x+(z<<8)+(y<<16)+(s<<22);auto &c=diagnosticCache[(uint32_t(key)*2654435761u)>>19];if(c.key==key)return c.block;
 int b=0;for(int j=s-1;j>=0&&!b;--j)for(int k=0;k<s&&!b;++k)for(int i=0;i<s&&!b;++i)b=worldGetVoxel(x+i,y+j,z+k);
 c.key=key;c.block=b;return b;
}
static int entryAxis(const LabRayEvent &e,int s){
 // Find the latest entry into the aligned cube along the actual ray.
 const int coords[3]={e.x,e.y,e.z};float best=-1e30f;int axis=0;
 for(int k=0;k<3;++k){int d=rayInfo[3+k];if(!d)continue;int lo=coords[k]&~(s-1);float boundary=lo+(d<0?s:0);float t=(boundary-rayInfo[k]/1048576.f)/(d/65536.f);if(t>best){best=t;axis=k;}}
 return axis;
}
// Same first occupied cube semantics as the individual occupancy previews.
static uint32_t occupancyColor(int s,uint32_t background){
 for(int i=0;i<rayCount;++i){const auto &e=rayEvents[i];const auto &o=rayEvents[0];
  if(s>1&&(e.x&~(s-1))==(o.x&~(s-1))&&(e.y&~(s-1))==(o.y&~(s-1))&&(e.z&~(s-1))==(o.z&~(s-1)))continue;
  if(e.kind==3||(e.kind==1&&e.value<s)){int b=s==1?e.value:representative(e.x,e.y,e.z,s);if(b)return diagnosticShade(b,s==1?rayHitAxis:entryAxis(e,s),rayInfo[4],e.t,true);}
 }
 return background;
}
static uint32_t hierarchyRGB(uint32_t background){
 const uint32_t p1=occupancyColor(1,background),p2=occupancyColor(2,background),p4=occupancyColor(4,background),p8=occupancyColor(8,background);
 const unsigned gray=(red8(p1)+green8(p1)+blue8(p1))/3;
 return rgba((gray+2*red8(p2))/3,(gray+2*green8(p4))/3,(gray+2*blue8(p8))/3);
}
// A common frame-wide scale preserves relative counts between hierarchy levels.
// One traversal per pixel (or one native frame) supplies all four counters.
static void renderVisitRGB(){
 unsigned cap=1;
 for(const auto &c:visitRGBCounts)for(unsigned v:c)if(v>cap)cap=v;
 memset(metricSummary,0,sizeof(metricSummary));memset(metricHistogram,0,sizeof(metricHistogram));
 metricSummary[3]=cap;
 for(int y=0;y<VIEW_H;++y)for(int x=0;x<SCREEN_W;++x){
  const int i=y*SCREEN_W+x;const auto &c=visitRGBCounts[i];
  const unsigned den=3*cap;
  diagnosticPixels[i]=rgba(255u*(c[0]+2u*c[1])/den,255u*(c[0]+2u*c[2])/den,255u*(c[0]+2u*c[3])/den);
  if(cfg.show_crosshair&&((x==SCREEN_W/2&&abs(y-VIEW_H/2)<=3)||(y==VIEW_H/2&&abs(x-SCREEN_W/2)<=3)))diagnosticPixels[i]=0xffffffffu;
 }
}
// A geometric edge is a change of oriented supporting plane, not a tile change.
static uint32_t wirePlane(uint32_t key,const NativeRay &r){
 if(!key)return 0;--key; const int axis=r.axis;
 const int d=axis==0?r.dx:axis==1?r.dy:r.dz;
 const unsigned cell=(key>>(axis*WIRE_COORD_BITS))&WIRE_COORD_MASK;
 return 1u+((cell+(d<0?1u:0u))<<3)+unsigned(axis)*2+(d<0?1u:0u);
}
static uint32_t wireColor(const NativeRay &r){
 const auto &c=diagnosticColors[r.block&15];
 const int shade=r.axis==1?(r.dy<0?0:3):r.axis==0?1:2;
 const int mul[4]={255,199,230,140};   // Chunk inspector face shades: 1, .78, .9, .55 of 255
 float dx=r.dx/65536.f,dy=r.dy/65536.f,dz=r.dz/65536.f;
 float d=r.t/1048576.f*sqrtf(dx*dx+dy*dy+dz*dz);
 float f=1.f; if(cfg.fog_enabled){float end=cfg.max_ray_steps,start=end*.25f;if(d>start)f=1.f-(d-start)/(end-start);if(f<0)f=0;}
 return rgba(int(c[0]*mul[shade]*f/255),int(c[1]*mul[shade]*f/255),int(c[2]*mul[shade]*f/255));
}
static float wireDepth(int i){const auto &r=nativeRays[i];float x=r.dx/65536.f,y=r.dy/65536.f,z=r.dz/65536.f;return r.t/1048576.f*sqrtf(x*x+y*y+z*z);}
static void renderWireframe(int mode){
 for(int y=VIEW_H-1;y>=0;--y)for(int x=SCREEN_W-1;x>=0;--x){
  const int i=y*SCREEN_W+x;const uint32_t k=diagnosticPixels[i];int owner=-1;
  const int neighbors[2]={x?i-1:-1,y?i-SCREEN_W:-1};
  for(int j:neighbors){if(j<0)continue;const uint32_t q=diagnosticPixels[j];
   bool edge=wirePlane(k,nativeRays[i])!=wirePlane(q,nativeRays[j]) || (mode==27 && k!=q);
   if(!edge)continue;
   int candidate=!k?j:!q?i:wireDepth(i)<wireDepth(j)?i:j;
   if(diagnosticPixels[candidate] && (owner<0||wireDepth(candidate)<wireDepth(owner)))owner=candidate;
  }
  diagnosticPixels[i]=owner<0?0xff000000u:wireColor(nativeRays[owner]);
  if(cfg.show_crosshair&&((x==SCREEN_W/2&&abs(y-VIEW_H/2)<=3)||(y==VIEW_H/2&&abs(x-SCREEN_W/2)<=3)))diagnosticPixels[i]=0xffffffffu;
 }
}
static inline bool faceWireEdge(const NativeRay &r){
 if(!r.block)return false;
 const int edge=FP_ONE>>4; // 1/16 voxel thick in face space.
 const int u=r.u&(FP_ONE-1),v=r.v&(FP_ONE-1);
 return u<edge||u>=FP_ONE-edge||v<edge||v>=FP_ONE-edge;
}
static uint32_t normalMapColor(const NativeRay &r){
 if(!r.block)return 0xff000000u;
 // World-space axis-aligned face normal, encoded from [-1,+1] to [0,255].
 int nx=0,ny=0,nz=0;
 if(r.axis==0)nx=r.dx>0?-1:1;
 else if(r.axis==1)ny=r.dy>0?-1:1;
 else nz=r.dz>0?-1:1;
 return rgba(nx<0?0:nx>0?255:128,ny<0?0:ny>0?255:128,nz<0?0:nz>0?255:128);
}
static void renderNormalMap(){
 for(int y=0;y<VIEW_H;++y)for(int x=0;x<SCREEN_W;++x){
  const int i=y*SCREEN_W+x;
  diagnosticPixels[i]=normalMapColor(nativeRays[i]);
  if(cfg.show_crosshair&&((x==SCREEN_W/2&&abs(y-VIEW_H/2)<=3)||(y==VIEW_H/2&&abs(x-SCREEN_W/2)<=3)))diagnosticPixels[i]=0xffffffffu;
 }
}
// Camera-local normal visualization. The camera-facing pole is deliberately
// white; away from that pole, RGB carries the camera-space normal direction.
static uint32_t localNormalMapColor(const NativeRay &r){
 if(!r.block)return 0xff000000u;
 int wx=0,wy=0,wz=0;
 if(r.axis==0)wx=r.dx>0?-1:1;
 else if(r.axis==1)wy=r.dy>0?-1:1;
 else wz=r.dz>0?-1:1;
 const float cp=cosf(player.pitch),sp=sinf(player.pitch);
 const float cy=cosf(player.yaw),sy=sinf(player.yaw);
 const float rightX=-sy,rightY=0.0f,rightZ=cy;
 const float upX=-sp*cy,upY=cp,upZ=-sp*sy;
 const float forwardX=-cp*cy,forwardY=-sp,forwardZ=-cp*sy;
 const float nx=wx*rightX+wy*rightY+wz*rightZ;
 const float ny=wx*upX+wy*upY+wz*upZ;
 const float nz=wx*forwardX+wy*forwardY+wz*forwardZ;
 const float dominant=__builtin_fabsf(forwardX)>__builtin_fabsf(forwardY)?(__builtin_fabsf(forwardX)>__builtin_fabsf(forwardZ)?__builtin_fabsf(forwardX):__builtin_fabsf(forwardZ)):(__builtin_fabsf(forwardY)>__builtin_fabsf(forwardZ)?__builtin_fabsf(forwardY):__builtin_fabsf(forwardZ));
 const float facing=nz>0.0f&&dominant>0.0f?nz/dominant:0.0f;
 const int cr=(int)(128.0f+127.0f*nx+0.5f);
 const int cg=(int)(128.0f+127.0f*ny+0.5f);
 const int cb=(int)(128.0f+127.0f*nz+0.5f);
 const int blend=facing>=1.0f?255:facing<=0.0f?0:(int)(facing*255.0f+0.5f);
 const int rr=(cr*(255-blend)+255*blend+127)/255;
 const int gg=(cg*(255-blend)+255*blend+127)/255;
 const int bb=(cb*(255-blend)+255*blend+127)/255;
 return rgba(rr,gg,bb);
}
static void renderLocalNormalMap(){
 for(int y=0;y<VIEW_H;++y)for(int x=0;x<SCREEN_W;++x){
  const int i=y*SCREEN_W+x;
  diagnosticPixels[i]=localNormalMapColor(nativeRays[i]);
  if(cfg.show_crosshair&&((x==SCREEN_W/2&&abs(y-VIEW_H/2)<=3)||(y==VIEW_H/2&&abs(x-SCREEN_W/2)<=3)))diagnosticPixels[i]=0xffffffffu;
 }
}
static void renderFaceWireframe(){
 for(int y=0;y<VIEW_H;++y)for(int x=0;x<SCREEN_W;++x){
  const int i=y*SCREEN_W+x;
  diagnosticPixels[i]=faceWireEdge(nativeRays[i])?wireColor(nativeRays[i]):0xff000000u;
  if(cfg.show_crosshair&&((x==SCREEN_W/2&&abs(y-VIEW_H/2)<=3)||(y==VIEW_H/2&&abs(x-SCREEN_W/2)<=3)))diagnosticPixels[i]=0xffffffffu;
 }
}
// Distance samples use Q6 blocks; 65535 denotes no hit (not zero distance).
static uint16_t distanceSample(int32_t t,int32_t dx,int32_t dy,int32_t dz){
 float x=dx/65536.f,y=dy/65536.f,z=dz/65536.f;
 float q=t/1048576.f*sqrtf(x*x+y*y+z*z)*64.f;
 return q>=65534.f?65534:q<=0?0:uint16_t(q+0.5f);
}
static void finishDistance(){
 uint32_t lo=65535,hi=0,sum=0,count=0;
 memset(metricHistogram,0,sizeof(metricHistogram));
 for(unsigned v:metricPixels){if(v==65535)continue;if(v<lo)lo=v;if(v>hi)hi=v;sum+=v;++count;}
 const uint32_t cap=hi?hi:1;
 metricSummary[0]=count?lo:0;metricSummary[1]=hi;metricSummary[2]=sum;metricSummary[3]=cap;
 for(unsigned i=0;i<128*112;++i){unsigned v=metricPixels[i];if(v==65535)diagnosticPixels[i]=rgba(12,20,28);else{++metricHistogram[v*31/cap];diagnosticPixels[i]=heatColor(float(v)/cap);}}
 if(cfg.show_crosshair)for(int y=0;y<112;++y)for(int x=0;x<128;++x)if((x==64&&abs(y-56)<=3)||(y==56&&abs(x-64)<=3))diagnosticPixels[y*128+x]=0xffffffffu;
}
extern "C" uint32_t* labDiagnostic(int mode){
 // The reference pass traces a full frame outside engineRenderViewport().
 // Publish only this frame's ray demand and touched slots to streaming.
 resFrameBegin();
 const auto prev=renderer_mode; renderer_mode=0; rebuildRenderYBounds(); renderer_mode=prev; diagnosticBatch=true;memset(diagnosticCache,0,sizeof(diagnosticCache));
 for(int y=0;y<VIEW_H;++y)for(int x=0;x<SCREEN_W;++x){
  labTraceRay(x,y);uint32_t color=sky888(rayInfo[4]);
  if(mode==27||mode==28||mode==29||mode==30||mode==31){color=0;auto &r=nativeRays[y*SCREEN_W+x];r={};if(rayCount&&rayEvents[rayCount-1].kind==3){const auto &e=rayEvents[rayCount-1];if(mode!=29&&mode!=30&&mode!=31)color=voxelKey(e.x,e.y,e.z);r.block=e.value;r.axis=rayHitAxis;r.t=e.t;r.dx=rayInfo[3];r.dy=rayInfo[4];r.dz=rayInfo[5];
    const int32_t ox=rayInfo[0],oy=rayInfo[1],oz=rayInfo[2];
    const int32_t hx=ox+int32_t((int64_t(rayInfo[3])*e.t)>>16),hy=oy+int32_t((int64_t(rayInfo[4])*e.t)>>16),hz=oz+int32_t((int64_t(rayInfo[5])*e.t)>>16);
    if(rayHitAxis==0){r.u=hz;r.v=hy;}else if(rayHitAxis==1){r.u=hx;r.v=hz;}else{r.u=hx;r.v=hy;}}}
  else if(mode==26)memcpy(visitRGBCounts[y*SCREEN_W+x],rayCounters,4*sizeof(uint16_t));
  else if(mode>=8&&mode<=19)metricPixels[y*SCREEN_W+x]=metricValue(mode);
  else if(mode==1){metricPixels[y*SCREEN_W+x]=rayCount&&rayEvents[rayCount-1].kind==3?distanceSample(rayEvents[rayCount-1].t,rayInfo[3],rayInfo[4],rayInfo[5]):65535;}
  else if(mode==2||mode==7){
   if(rayCount&&rayEvents[rayCount-1].kind==3){const auto &e=rayEvents[rayCount-1];
    if(mode==2)color=diagnosticShade(e.value,rayHitAxis,rayInfo[4],e.t,false);
    else if(mode==7)color=diagnosticFlatTexture(rayTexturePal,e.t,rayInfo[4]);
    else {float dx=rayInfo[3]/65536.f,dy=rayInfo[4]/65536.f,dz=rayInfo[5]/65536.f;float d=e.t/1048576.f*sqrtf(dx*dx+dy*dy+dz*dz);color=heatColor(d/cfg.max_ray_steps);}
   }else if(mode==1)color=rgba(12,20,28);
  }else if(mode>=3&&mode<=6)color=occupancyColor(1<<(mode-3),color);
  else if(mode==25)color=hierarchyRGB(color);
  if(mode!=27 && mode!=28 && mode!=29 && mode!=30 && mode!=31 && cfg.show_crosshair && ((x==SCREEN_W/2&&abs(y-VIEW_H/2)<=3)||(y==VIEW_H/2&&abs(x-SCREEN_W/2)<=3)))color=0xffffffffu;
  diagnosticPixels[y*SCREEN_W+x]=color;
 }
 if(mode==27||mode==28)renderWireframe(mode);
 else if(mode==29)renderFaceWireframe();
 else if(mode==30)renderNormalMap();
 else if(mode==31)renderLocalNormalMap();
 else if(mode==26)renderVisitRGB();
 else if(mode==1)finishDistance();
 else if(mode>=8&&mode<=19){uint32_t lo=65535,hi=0,sum=0;memset(metricHistogram,0,sizeof(metricHistogram));
  for(auto v:metricPixels){if(v<lo)lo=v;if(v>hi)hi=v;sum+=v;}
  uint32_t cap=mode==8?cfg.max_ray_steps:(hi?hi:1);metricSummary[0]=lo;metricSummary[1]=hi;metricSummary[2]=sum;metricSummary[3]=cap;
  for(int y=0;y<VIEW_H;++y)for(int x=0;x<SCREEN_W;++x){int i=y*SCREEN_W+x;uint32_t v=metricPixels[i];unsigned bin=v*31/cap;if(bin>31)bin=31;++metricHistogram[bin];diagnosticPixels[i]=heatColor(float(v)/cap);if(cfg.show_crosshair && ((x==SCREEN_W/2&&abs(y-VIEW_H/2)<=3)||(y==VIEW_H/2&&abs(x-SCREEN_W/2)<=3)))diagnosticPixels[i]=0xffffffffu;}
 }else{memset(metricSummary,0,sizeof(metricSummary));memset(metricHistogram,0,sizeof(metricHistogram));}
 diagnosticBatch=false;
 resFrameEnd(worldNowMs());
 return diagnosticPixels;
}

// Browser-only H-Sweep cache efficiency. Keep raw fills/hits in the existing
// four-counter scratch buffer so the UI can compute weighted rates by column.
// The two unused channels are zero; mode 26 still writes its usual RGB counts.
static void renderHSweepCacheRate(){
 uint32_t lo=100,hi=0,sum=0,valid=0;
 const int colors[3][3]={{205,65,40},{255,204,80},{44,215,210}};
 for(unsigned i=0;i<128*112;++i){
  const auto &r=nativeRays[i];
  const unsigned fills=r.count[3],hits=r.count[8],total=fills+hits;
  visitRGBCounts[i][0]=fills;visitRGBCounts[i][1]=hits;
  visitRGBCounts[i][2]=visitRGBCounts[i][3]=0;
  if(!total){metricPixels[i]=65535;diagnosticPixels[i]=rgba(15,23,33);continue;}
  const unsigned rate=(hits*100U+total/2)/total;
  metricPixels[i]=rate;if(rate<lo)lo=rate;if(rate>hi)hi=rate;sum+=rate;++valid;
  ++metricHistogram[rate*31/100];
  const unsigned part=rate>=50?1:0,t=rate-part*50;
  const auto &a=colors[part];const auto &b=colors[part+1];
  diagnosticPixels[i]=rgba((a[0]*(50-t)+b[0]*t+25)/50,
                           (a[1]*(50-t)+b[1]*t+25)/50,
                           (a[2]*(50-t)+b[2]*t+25)/50);
 }
 metricSummary[0]=valid?lo:0;metricSummary[1]=hi;metricSummary[2]=sum;metricSummary[3]=100;
}

// Hit/metric diagnostics from the selected native renderer. 4³/2³/8³
// occupied-cube visualization remains explicitly an HDDA reference.
extern "C" uint32_t* labNativeDiagnostic(int mode,int renderer,int width){
 if(mode==32&&renderer!=4)return nullptr;
 if(renderer==0||(mode>=4&&mode<=6))return labDiagnostic(mode);
 if(renderer<1||renderer>4||(renderer==4&&width!=16)||mode<1||(mode>24&&mode!=26&&mode!=27&&mode!=28&&mode!=29&&mode!=30&&mode!=31&&mode!=32)||!validPlaneWidth(width))return nullptr;
 memset(nativeRays,0,sizeof(nativeRays));if(mode==27||mode==28||mode==29||mode==31)memset(diagnosticPixels,0,sizeof(diagnosticPixels));wireCapture=mode==27||mode==28;nativeActive=true;labRender(renderer,width,1);nativeActive=false;wireCapture=false;
 memset(metricSummary,0,sizeof(metricSummary));memset(metricHistogram,0,sizeof(metricHistogram));
 if(mode==27||mode==28)renderWireframe(mode);
 else if(mode==29)renderFaceWireframe();
 else if(mode==30)renderNormalMap();
 else if(mode==31)renderLocalNormalMap();
 else if(mode==26){for(unsigned i=0;i<128*112;++i)memcpy(visitRGBCounts[i],nativeRays[i].count,4*sizeof(uint16_t));renderVisitRGB();}
 else if(mode==32)renderHSweepCacheRate();
 else if(mode==1){for(unsigned i=0;i<128*112;++i){const auto &r=nativeRays[i];metricPixels[i]=r.block?distanceSample(r.t,r.dx,r.dy,r.dz):65535;}finishDistance();}
 else if(mode>=8){uint32_t lo=65535,hi=0,sum=0;for(unsigned i=0;i<128*112;++i){const auto &r=nativeRays[i];int v=metricFor(mode,r.steps,r.count);if(v>65535)v=65535;metricPixels[i]=v;if(unsigned(v)<lo)lo=v;if(unsigned(v)>hi)hi=v;sum+=v;}const uint32_t cap=mode==8&&renderer>=2?cfg.max_ray_steps:(hi?hi:1);metricSummary[0]=lo;metricSummary[1]=hi;metricSummary[2]=sum;metricSummary[3]=cap;for(unsigned i=0;i<128*112;++i){unsigned v=metricPixels[i],bin=v*31/cap;if(bin>31)bin=31;++metricHistogram[bin];diagnosticPixels[i]=heatColor(float(v)/cap);}}
 else for(unsigned i=0;i<128*112;++i){const auto &r=nativeRays[i];uint32_t color=sky888(framebuffer[i]==skyColor(8000)?8000:0);if(r.block){if(mode==1){float x=r.dx/65536.f,y=r.dy/65536.f,z=r.dz/65536.f;float d=r.t/1048576.f*sqrtf(x*x+y*y+z*z);color=heatColor(d/cfg.max_ray_steps);}else if(mode==7){const int tu=(r.u>>(FP_SHIFT-4))&15,tv=15-((r.v>>(FP_SHIFT-4))&15);const int pal=platformReadByte((r.axis==1&&r.dy<0?top_atlas:tex_atlas).ptr(r.block,tv*16+tu));color=diagnosticFlatTexture(pal,r.t,r.dy);}else color=diagnosticShade(r.block,r.axis,r.dy,r.t,mode==3);}else if(mode==1)color=rgba(12,20,28);diagnosticPixels[i]=color;}
 if(cfg.show_crosshair)for(int y=0;y<112;++y)for(int x=0;x<128;++x)if((x==64&&abs(y-56)<=3)||(y==56&&abs(x-64)<=3))diagnosticPixels[y*128+x]=0xffffffffu;
 return diagnosticPixels;
}
