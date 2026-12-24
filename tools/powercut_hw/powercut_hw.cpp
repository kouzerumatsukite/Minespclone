// Power-cut test firmware for R55 (production regionstore) and R6E1 (tools/sol_r64_eof.h), nosdk8266.
// WARNING: formats the board's LittleFS area (0x200000..0x3F7FFF) on first boot and uses flash sectors
// 0x3F8000 and 0x3F9000 for the oracle. Never flash on a board whose stored world you want to keep.
//
// Oracle: a raw-flash log (ROM SPIRead/SPIWrite/SPIEraseSector, no LittleFS) that records, after each
// store reports success, "edit n of store s acknowledged". Edits are a pure function of (store, n), so
// after any reboot the expected contents are: edits 1..ACK present, edit ACK+1 old-or-whole, nothing else.
#include "powercut_platform.h"
#include "../../firmware/minespclone/src/app/device_diagnostics.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include "../../firmware/minespclone/src/core/firmware_version.h"

#include <stdarg.h>
static int pcPrintf(const char* fmt,...){
  char buf[256];va_list ap;va_start(ap,fmt);int n=vsnprintf(buf,sizeof buf,fmt,ap);va_end(ap);
  for(int i=0;i<n&&i<int(sizeof buf)-1;++i)nosdk_uart_putc(buf[i]);
  return n;
}
#define printf pcPrintf
#ifndef PC_PLANT
#define PC_PLANT 0            // 0 normal; 1 lose an acknowledged R55 edit; 2 lose an acknowledged R6E1 edit
#endif
#ifndef PC_PLANT_FROM
#define PC_PLANT_FROM 40
#endif

namespace lab {
struct Raw {
  uint8_t bytes[256];
  uint8_t* data(){return bytes;}
  const uint8_t* data()const{return bytes;}
  bool operator==(const Raw& r)const{return !memcmp(bytes,r.bytes,sizeof bytes);}
};
using Rec=regionstore::Record;
static void put(uint8_t* p,uint32_t v){regionstore::put32(p,v);}
static uint32_t get(const uint8_t* p){return regionstore::read32(p);}
static int measuredRead(PlatformFile& f,uint8_t* p,size_t n,const char* s=nullptr){return platformFileRead(f,p,n,s);}
static size_t measuredWrite(PlatformFile& f,const uint8_t* p,size_t n,const char* s=nullptr){return platformFileWrite(f,p,n,s);}
static PlatformFile measuredOpen(const char* p,const char* m){return platformOpen(p,m);}
static bool measuredSeek(PlatformFile& f,uint32_t n,int m,const char* s=nullptr){return platformFileSeek(f,n,m,s);}
static size_t measuredSize(PlatformFile& f,const char* s=nullptr){return platformFileSize(f,s);}
static bool measuredExists(const char* p){return platformExists(p);}
static void measuredClose(PlatformFile& f,const char* s=nullptr){platformFileClose(f,s);}
static bool measuredFinish(PlatformFile& f,const char* s=nullptr){return platformFinishWrite(f,s);}
static bool measuredRemove(const char* p){return platformRemove(p);}
static bool measuredRename(const char* a,const char* b){return platformRename(a,b);}
static int readRec(PlatformFile& f,Rec& r,const char* p,bool eof=false){
  int n=measuredRead(f,r.h,10,p);
  if(n==0&&eof)return 0;
  if(n!=10)return -2;
  regionstore::readRecordLength(r);
  if(r.h[0]!='M'||r.h[1]!='R'||r.h[3]!=1||r.n>260)return -1;
  if(r.n&&measuredRead(f,r.buf,r.n,p)!=(int)r.n)return -2;
  return regionstore::checksum(r.h[2],r.buf,r.n)==get(r.h+6)?1:-1;
}
#include "../sol_r64_eof.h"
} // namespace lab
using lab::Raw;

// ------------------------------------------------------------------ raw flash oracle
namespace oracle {
constexpr uint32_t SECTOR[2]={0x3F8,0x3F9};
constexpr uint32_t MAGIC_REC=0x32544350u, MAGIC_HDR=0x32484350u; // "PCT2", "PCH2"
constexpr unsigned SLOTS=256, IDS=32;
enum Id:unsigned {
  ID_VER=0, ID_BOOTS, ID_PASSES, ID_ACK0, ID_ACK1, ID_BEGIN0, ID_BEGIN1,
  ID_CB0, ID_CB1, ID_CE0, ID_CE1,
  ID_CUT_ED0, ID_CUT_ED1, ID_CUT_CP0, ID_CUT_CP1, ID_CUT_IDLE,
  ID_FAIL, ID_FAIL1, ID_FAIL2, ID_XSEG0, ID_LASTC0, ID_LASTC1
};
struct Slot {uint32_t magic,id,val,crc;};
static uint32_t crcOf(const Slot& s){
  uint32_t h=2166136261u;const uint8_t* p=(const uint8_t*)&s;
  for(unsigned i=0;i<12;++i)h=(h^p[i])*16777619u;
  return h;
}
static uint32_t vals[IDS];
static bool has[IDS];
static int active=-1;
static uint32_t generation=0;
static unsigned nextSlot=1;
static bool ioError=false;

static bool readSlot(unsigned sector,unsigned slot,Slot& s){
  return nosdk_flash_read(SECTOR[sector]*4096u+slot*16u,&s,16)==0;
}
static bool blank(const Slot& s){const uint32_t* p=(const uint32_t*)&s;return p[0]==~0u&&p[1]==~0u&&p[2]==~0u&&p[3]==~0u;}
static bool writeSlot(unsigned sector,unsigned slot,const Slot& s){
  // Read back: on a worn or bad sector the write call can succeed without the data being there.
  Slot back;
  if(nosdk_flash_write(SECTOR[sector]*4096u+slot*16u,&s,16)!=0||!readSlot(sector,slot,back)||memcmp(&back,&s,16)){ioError=true;return false;}
  return true;
}
static Slot makeRec(unsigned id,uint32_t val){Slot s={MAGIC_REC,id,val,0};s.crc=crcOf(s);return s;}
// Scans one sector. Returns generation (0 if the header is invalid) and fills v/h/next.
static uint32_t scan(unsigned sector,uint32_t* v,bool* h,unsigned& next){
  Slot hd;
  if(!readSlot(sector,0,hd)||hd.magic!=MAGIC_HDR||hd.crc!=crcOf(hd)||!hd.id)return 0;
  for(unsigned i=0;i<IDS;++i){v[i]=0;h[i]=false;}
  next=1;
  for(unsigned i=1;i<SLOTS;++i){
    Slot s;if(!readSlot(sector,i,s))return 0;
    if(blank(s))break;
    next=i+1;
    if(s.magic==MAGIC_REC&&s.crc==crcOf(s)&&s.id<IDS){v[s.id]=s.val;h[s.id]=true;}
  }
  return hd.id;
}
static bool load(){
  uint32_t v[2][IDS];bool h[2][IDS];unsigned nx[2]={1,1};uint32_t g[2];
  for(unsigned s=0;s<2;++s)g[s]=scan(s,v[s],h[s],nx[s]);
  if(!g[0]&&!g[1])return false;
  const unsigned a=g[0]>g[1]?0:1;
  memcpy(vals,v[a],sizeof vals);memcpy(has,h[a],sizeof has);
  active=a;generation=g[a];nextSlot=nx[a];
  return true;
}
static bool rotate(){
  const unsigned o=active<0?0:1-active;
  if(nosdk_flash_erase_sector(SECTOR[o])!=0){ioError=true;return false;}
  unsigned n=1;
  for(unsigned i=0;i<IDS;++i)if(has[i]){if(!writeSlot(o,n,makeRec(i,vals[i])))return false;++n;}
  Slot hd={MAGIC_HDR,generation+1,0,0};hd.crc=crcOf(hd);   // header last: a cut leaves the old sector active
  if(!writeSlot(o,0,hd))return false;
  active=o;++generation;nextSlot=n;
  return true;
}
static bool init(){
  for(unsigned i=0;i<IDS;++i){vals[i]=0;has[i]=false;}
  active=-1;generation=0;
  if(nosdk_flash_erase_sector(SECTOR[1])!=0){ioError=true;return false;}
  vals[ID_VER]=2;has[ID_VER]=true;
  return rotate();
}
static bool set(unsigned id,uint32_t val){
  vals[id]=val;has[id]=true;
  if(nextSlot>=SLOTS)return rotate();
  if(!writeSlot(active,nextSlot,makeRec(id,val)))return false;
  ++nextSlot;return true;
}
static uint32_t get(unsigned id){return vals[id];}
} // namespace oracle

// ------------------------------------------------------------------ workload
static uint32_t mix(uint32_t a,uint32_t b){
  uint32_t x=a*0x9E3779B1u+b*0x85EBCA6Bu+0x7F4A7C15u;
  x^=x>>16;x*=0x7FEB352Du;x^=x>>15;x*=0x846CA68Bu;x^=x>>16;return x;
}
static const unsigned UNIVERSE[2]={256,256};      // R55: 2 banks x 2 files x 64 keys; R6E1: 256 keys
static const char* const NAME[2]={"R55","R6E1"};
static unsigned keyOf(unsigned s,uint32_t n){
  const uint32_t h=mix(s+1,n);
  if((h&7)<3)return ((h>>8)&15)*(UNIVERSE[s]/16);          // hot keys: many overwrites
  return (h>>8)%UNIVERSE[s];
}
static void valueOf(unsigned s,uint32_t n,unsigned key,Raw& r){
  uint32_t h=mix(s+11,n^0xA5A5u);
  if(h%11==0){memset(r.bytes,0,256);return;}               // explicit-air style record
  const unsigned mode=(h>>4)&3;
  uint32_t rng=mix(h,key);
  memset(r.bytes,0,256);
  unsigned pos=0;
  while(pos<512){
    rng=mix(rng,pos);
    unsigned run=mode==3?1:1+(rng>>8)%40, mat=mode==3?(rng>>4)&15:(rng>>4)&7;
    for(unsigned i=0;i<run&&pos<512;++i,++pos)r.bytes[pos>>1]|=uint8_t(mat<<((pos&1)*4));
  }
  for(unsigned i=0;i<8;++i){r.bytes[i>>1]&=uint8_t(~(15u<<((i&1)*4)));r.bytes[i>>1]|=uint8_t(((n>>(4*i))&15u)<<((i&1)*4));}
}
static void keyPath(unsigned s,unsigned L,char* p,unsigned& local){
  if(s==0){
    const unsigned f=L>>6;local=L&63;
    regionstore::path(p,96,3,0,0,int((f>>1)*16+(f&1)*4));
  }else{snprintf(p,96,"/p0/r6e.dat");local=L;}
}
static lab::sol_eof::Scratch* scratch=nullptr;
static lab::sol_eof::Store* r6e=nullptr;
// Time spent inside the production regionstore::scanDetailed(), by where the record was found (ScanSource).
static uint32_t scanCount[4],scanUs[4];
static bool readKey(unsigned s,unsigned L,Raw& raw){ // 1 present, 0 absent, <0 error
  char p[96];unsigned k;keyPath(s,L,p,k);
  if(s==0){
    regionstore::ScanInfo info={};const uint32_t before=regionstore::cacheStats.lookupUs;
    const int r=regionstore::scanDetailed(p,k,raw.data(),&info);
    ++scanCount[info.source&3];scanUs[info.source&3]+=regionstore::cacheStats.lookupUs-before;
    return r;
  }
  pcCheckedSync=true;const int r=r6e->read(p,k,raw);pcCheckedSync=false;return r;
}
static bool writeKey(unsigned s,unsigned L,const Raw& raw){
  char p[96];unsigned k;keyPath(s,L,p,k);
  if(s==0)return regionstore::append(p,k,raw.data());
  pcCheckedSync=true;const bool ok=r6e->append(p,k,raw);pcCheckedSync=false;return ok;
}
static bool compactStore(unsigned s,uint8_t dirtyMask){
  if(s==0){
    for(unsigned f=0;f<4;++f)if(dirtyMask&(1u<<f)){
      char p[96];regionstore::path(p,96,3,0,0,int((f>>1)*16+(f&1)*4));
      if(!regionstore::compact(p))return false;
    }
    return true;
  }
  pcCheckedSync=true;const bool ok=r6e->compact("/p0/r6e.dat");pcCheckedSync=false;return ok;
}
static uint8_t fileOf(unsigned s,unsigned L){return s==0?uint8_t(1u<<(L>>6)):1;}
static void coldAll(){
  regionstore::invalidateCache();
  if(r6e)r6e->cold();
}
static uint32_t fileSize(const char* p){
  PlatformFile f=platformOpen(p,"r");if(!f)return 0;
  const uint32_t n=uint32_t(platformFileSize(f,p));platformFileClose(f,p);return n;
}
// First edit >= PC_PLANT_FROM whose key is not edited again within the next 400 edits, so the loss stays visible.
static uint32_t plantEdit(unsigned s){
  static uint32_t cache[2]={0,0};
  if(cache[s])return cache[s];
  for(uint32_t e=PC_PLANT_FROM;;++e){
    bool reused=false;const unsigned k=keyOf(s,e);
    for(uint32_t m=e+1;m<=e+400&&!reused;++m)reused=keyOf(s,m)==k;
    if(!reused){cache[s]=e;return e;}
  }
}
static void plantTruncate(unsigned s,unsigned L,uint32_t size){
  char p[96],d[96];unsigned k;keyPath(s,L,p,k);
  const char* target=p;
  if(s==0){regionstore::variant(d,p,"_dirty.r55");target=d;}
  PlatformFile f=platformOpen(target,"r+");
  if(f){platformFileTruncate(f,size,target);platformFinishWrite(f,target);}
  coldAll();
}

// Compaction spacing varies so that R55 dirty logs sometimes grow past several 4 KiB checkpoint segments
// (V64du writes an aligned checkpoint at every 4096-byte boundary of a tall dirty log) and sometimes stay short.
static uint32_t compactInterval(unsigned s,uint32_t count){
  static const uint32_t tab[2][4]={{30,120,400,800},{40,100,300,300}};
  return tab[s][mix(s+77,count)&3];
}

// ------------------------------------------------------------------ verification
struct Verdict {bool pass=true;unsigned store=0,key=0,code=0;uint32_t expectedN=0,info=0;};
enum {F_MOUNT=1,F_LOST=2,F_STALE=3,F_WRONG=4,F_READERR=5,F_PHANTOM=6,F_REFUSED=7,F_ORACLE=8,F_NEWER=9};
static const char* failName(unsigned c){
  switch(c){case F_MOUNT:return "mount failed after a cut";case F_LOST:return "acknowledged edit lost (key absent)";
   case F_STALE:return "acknowledged edit lost (older value)";case F_WRONG:return "value matches no edit (corrupt or torn)";
   case F_READERR:return "read error / store refused to open";case F_PHANTOM:return "unissued edit present";
   case F_REFUSED:return "store refused an edit";case F_ORACLE:return "oracle flash error";case F_NEWER:return "value from a later edit";}
  return "?";
}
static Verdict verifyStore(unsigned s,uint32_t acked){
  Verdict v;v.store=s;
  const unsigned U=UNIVERSE[s];
  static uint32_t last[256];
  for(unsigned i=0;i<U;++i)last[i]=0;
  for(uint32_t n=1;n<=acked;++n)last[keyOf(s,n)]=n;
  const unsigned inflightKey=keyOf(s,acked+1);
  for(unsigned L=0;L<U;++L){
    // Keys never edited are only sampled (a rotating eighth per boot): they cost a full file lookup each.
    if(!last[L]&&L!=inflightKey&&(L&7)!=(oracle::get(oracle::ID_BOOTS)&7))continue;
    Raw got;int r=readKey(s,L,got);
    if(r<0){v.pass=false;v.key=L;v.code=F_READERR;v.expectedN=last[L];return v;}
    Raw want;const uint32_t e=last[L];
    const bool haveWant=e!=0;if(haveWant)valueOf(s,e,L,want);
    if(r==0){
      if(!haveWant)continue;
      if(L==inflightKey&&false)continue;
      v.pass=false;v.key=L;v.code=F_LOST;v.expectedN=e;return v;
    }
    if(haveWant&&got==want)continue;
    if(L==inflightKey){Raw nw;valueOf(s,acked+1,L,nw);if(got==nw)continue;}
    v.pass=false;v.key=L;v.expectedN=e;
    if(!haveWant){v.code=F_PHANTOM;return v;}
    v.code=F_WRONG;
    for(uint32_t n=e;n-->1;){if(keyOf(s,n)==L){Raw old;valueOf(s,n,L,old);if(got==old){v.code=F_STALE;v.info=n;break;}}}
    for(uint32_t n=e+1;n<=acked+1&&n<=e+2000;++n){if(keyOf(s,n)==L){Raw nw;valueOf(s,n,L,nw);if(got==nw){v.code=F_NEWER;v.info=n;break;}}}
    return v;
  }
  return v;
}

// ------------------------------------------------------------------ LED and halting
static void led(bool on){digitalWrite(2,on?0:1);digitalWrite(16,on?0:1);} // both LEDs are active low
static void blinkN(unsigned n,unsigned onMs,unsigned offMs){
  for(unsigned i=0;i<n;++i){led(true);delay(onMs);led(false);delay(offMs);}
}
static void statusLine(const char* tag){
  printf("[PC] %s boots=%u passes=%u R55 acked=%u R6E1 acked=%u compacts R55=%u R6E1=%u 4KiB-segment crossings R55=%u cuts: edit55=%u edit6e=%u comp55=%u comp6e=%u idle=%u\n",tag,
    (unsigned)oracle::get(oracle::ID_BOOTS),(unsigned)oracle::get(oracle::ID_PASSES),
    (unsigned)oracle::get(oracle::ID_ACK0),(unsigned)oracle::get(oracle::ID_ACK1),
    (unsigned)oracle::get(oracle::ID_CE0),(unsigned)oracle::get(oracle::ID_CE1),(unsigned)oracle::get(oracle::ID_XSEG0),
    (unsigned)oracle::get(oracle::ID_CUT_ED0),(unsigned)oracle::get(oracle::ID_CUT_ED1),
    (unsigned)oracle::get(oracle::ID_CUT_CP0),(unsigned)oracle::get(oracle::ID_CUT_CP1),
    (unsigned)oracle::get(oracle::ID_CUT_IDLE));
  nosdk_uart_flush();
}
static void haltFail(){
  const unsigned code=oracle::get(oracle::ID_FAIL);
  for(unsigned t=0;;++t){
    printf("[PC] FAIL LATCHED: %s (store %s key %u, expected edit %u, info %u). Image kept for inspection. Send ZZZ over serial to wipe and restart the test.\n",
      failName(code),NAME[oracle::get(oracle::ID_FAIL1)&1],(unsigned)(oracle::get(oracle::ID_FAIL1)>>1),
      (unsigned)(oracle::get(oracle::ID_FAIL2)&0xFFFFFu),(unsigned)(oracle::get(oracle::ID_FAIL2)>>20));
    statusLine("status");
    for(unsigned i=0;i<10;++i){led(true);delay(100);led(false);delay(100);}
  }
}
static void latchFail(const Verdict& v){
  oracle::set(oracle::ID_FAIL1,(v.key<<1)|v.store);
  oracle::set(oracle::ID_FAIL2,(v.expectedN&0xFFFFFu)|(v.info<<20));
  oracle::set(oracle::ID_FAIL,v.code);
  printf("[PC] VERIFY FAIL store=%s key=%u code=%u (%s) expectedEdit=%u info=%u\n",NAME[v.store],v.key,v.code,failName(v.code),
    (unsigned)v.expectedN,(unsigned)v.info);
  haltFail();
}

// ------------------------------------------------------------------ main
static bool serialWipe(){
  static unsigned zs=0;
  while(Serial.available()){const int c=Serial.read();if(c=='Z'){if(++zs>=3)return true;}else zs=0;if(c=='S')statusLine("status");}
  return false;
}
static void wipeAndRestart(){
  printf("[PC] wiping test state\n");nosdk_uart_flush();
  nosdk_flash_erase_sector(oracle::SECTOR[0]);nosdk_flash_erase_sector(oracle::SECTOR[1]);
  printf("[PC] oracle erased; power-cycle the board to start a new test\n");nosdk_uart_flush();
  for(;;){nosdk_uart_pump();led(true);delay(500);led(false);delay(500);}
}

// ------------------------------------------------------------------ boot check (IRAM and DRAM only)
// Runs from nosdk_entry before the first instruction is fetched from flash (build.py inserts the call). V64du's first
// image died on a real board at the first instruction of setup() with exception 0, i.e. the fetched code was not the
// program. This tells the two possible reasons apart: wrong flash contents, or flash reads failing at a given clock.
#define PC_IRAM __attribute__((section(".iram.text"),noinline,optimize("no-tree-loop-distribute-patterns","no-jump-tables")))
#define PC_TEXT(name,text) static char name[] __attribute__((section(".data.pc")))=text
constexpr unsigned PC_CRC_SECTORS=64;
extern "C" { // filled in by build.py: length of the flash-mapped part and one FNV-1a word sum per 4 KiB sector
  extern volatile uint32_t pc_irom_bytes,pc_irom_sum[PC_CRC_SECTORS];
  volatile uint32_t pc_irom_bytes __attribute__((section(".data.pc")))=0xFFFFFFFFu;
  volatile uint32_t pc_irom_sum[PC_CRC_SECTORS] __attribute__((section(".data.pc")))={0xFFFFFFFFu};
  void Cache_Read_Disable(void);
  void Cache_Read_Enable(uint32_t,uint32_t,uint32_t);
}
PC_TEXT(t_head,"\n[PC] boot check: flash contents ");
PC_TEXT(t_ok,"OK");
PC_TEXT(t_bad,"WRONG");
PC_TEXT(t_at,", wrong sectors:");
PC_TEXT(t_sp," 0x");
PC_TEXT(t_read,"; program reads at ");
PC_TEXT(t_rom,"ROM clock ");
PC_TEXT(t_40,", 40 MHz ");
PC_TEXT(t_80,", 80 MHz ");
PC_TEXT(t_80mux,", 80 MHz + IO_MUX bit 8 ");
PC_TEXT(t_80sdk,", 80 MHz Espressif way ");
PC_TEXT(t_got," first=0x");
PC_TEXT(t_want," want=0x");
PC_TEXT(t_regs,"\n[PC] ROM flash registers: SPI_CTRL=0x");
PC_TEXT(t_clk," SPI_CLOCK=0x");
PC_TEXT(t_mux," IO_MUX_CONF=0x");
PC_TEXT(t_words," words=0x");
PC_TEXT(t_nl,"\n");
PC_TEXT(t_stop1,"[PC] STOPPED: the image is not in flash as built. Erase and flash it again; send this text if it repeats.\n");
PC_TEXT(t_stop2,"[PC] STOPPED: the image is in flash but the chip cannot read it reliably. Send this text.\n");
static PC_IRAM void bootPuts(const char* s){while(*s)nosdk_uart_putc(*s++);}
static PC_IRAM void bootHex(uint32_t v){
  int shift=28;while(shift&&!((v>>shift)&15))shift-=4;
  for(;shift>=0;shift-=4){const uint32_t d=(v>>shift)&15;nosdk_uart_putc(char(d<10?'0'+d:'a'+d-10));}
}
struct FlashClock{uint32_t ctrl,clock,mux;bool ctrlLast;};
// The SPI_CTRL / SPI_CLOCK write that comes last sets the divider (espemu hwtest16), so the order is part of the setting.
static PC_IRAM void bootSetClock(const FlashClock& c){
  volatile uint32_t* const ctrl=(volatile uint32_t*)0x60000208;
  volatile uint32_t* const clock=(volatile uint32_t*)0x60000218;
  Cache_Read_Disable();
  *(volatile uint32_t*)0x60000800=c.mux;
  if(c.ctrlLast){*clock=c.clock;*ctrl=c.ctrl;}else{*ctrl=c.ctrl;*clock=c.clock;}
  Cache_Read_Enable(0,0,1);     // enabling also flushes the cache
}
static uint32_t bootGot,bootWant; // first wrong word of the last bootCachedErrors()
// Compares every cached word with the per-sector sums' source (uncached reads at the ROM clock). Returns bad words.
static PC_IRAM uint32_t bootCachedErrors(const FlashClock& test,const FlashClock& rom){
  uint32_t bad=0,ref[64];
  for(uint32_t off=0;off<pc_irom_bytes;off+=256){
    nosdk_flash_read(0x10000u+off,ref,256);
    bootSetClock(test);
    const volatile uint32_t* mapped=(const volatile uint32_t*)(0x40210000u+off);
    for(unsigned i=0;i<64&&off+4*i<pc_irom_bytes;++i){
      const uint32_t v=mapped[i];
      if(v!=ref[i]&&!bad++){bootGot=v;bootWant=ref[i];}
    }
    bootSetClock(rom);
  }
  return bad;
}
static PC_IRAM void bootReport(const char* label,uint32_t bad){
  bootPuts(label);bootPuts(bad?t_bad:t_ok);
  if(bad){bootPuts(t_words);bootHex(bad);bootPuts(t_got);bootHex(bootGot);bootPuts(t_want);bootHex(bootWant);}
}
extern "C" PC_IRAM void pc_boot_check(void){
  const FlashClock rom={*(volatile uint32_t*)0x60000208,*(volatile uint32_t*)0x60000218,*(volatile uint32_t*)0x60000800,false};
  uint32_t buf[64],wrong=0;
  bootPuts(t_head);
  for(uint32_t sector=0;sector*4096u<pc_irom_bytes;++sector){
    uint32_t h=2166136261u;
    for(uint32_t off=sector*4096u;off<(sector+1)*4096u&&off<pc_irom_bytes;off+=256){
      nosdk_flash_read(0x10000u+off,buf,256);
      for(unsigned i=0;i<64&&off+4*i<pc_irom_bytes;++i)h=(h^buf[i])*16777619u;
    }
    if(h!=pc_irom_sum[sector]){if(!wrong++){bootPuts(t_bad);bootPuts(t_at);}bootPuts(t_sp);bootHex(0x10000u+sector*4096u);}
  }
  if(!wrong)bootPuts(t_ok);
  bootPuts(t_read);
  const uint32_t romBad=bootCachedErrors(rom,rom);
  bootReport(t_rom,romBad);
  // Information only: the test itself stays at the ROM clock. t_80 is what nosdk8266 and nonos8266 write for FLASH_MHZ=80.
  // t_80sdk is Espressif's esp_spi_flash_init() for 80 MHz: SPI_CTRL bit 12 with the divider cleared, plus IO_MUX bit 8.
  bootReport(t_40,bootCachedErrors({rom.ctrl,0x00001001u,rom.mux,false},rom));
  bootReport(t_80,bootCachedErrors({rom.ctrl,0x80000000u,rom.mux,false},rom));
  bootReport(t_80mux,bootCachedErrors({rom.ctrl,0x80000000u,rom.mux|0x100u,false},rom));
  bootReport(t_80sdk,bootCachedErrors({(rom.ctrl&~0xFFFu)|0x1000u,rom.clock,rom.mux|0x100u,true},rom));
  bootPuts(t_regs);bootHex(rom.ctrl);bootPuts(t_clk);bootHex(rom.clock);bootPuts(t_mux);bootHex(rom.mux);
  bootPuts(t_nl);nosdk_uart_flush();
  while(wrong||romBad){
    bootPuts(wrong?t_stop1:t_stop2);nosdk_uart_flush();
    for(volatile uint32_t i=0;i<30000000u;++i){}
  }
}

extern "C" void setup(){
  pinMode(2,OUTPUT);pinMode(16,OUTPUT);led(false);
  printf("\n[PC] power-cut test V3, engine " MINESPCLONE_VERSION ", R55 (production regionstore) + R6E1 (5ee25b5) plant=%d. Uses flash 0x200000-0x3F9FFF; first boot erases the stored world.\n",(int)PC_PLANT);
  const uint32_t t0=millis();
  const bool haveOracle=oracle::load();
  bool firstBoot=false;
  if(!haveOracle){
    firstBoot=true;
    printf("[PC] FIRST BOOT: formatting LittleFS and initialising the oracle\n");nosdk_uart_flush();
    if(!LittleFS.format()){printf("[PC] format failed\n");for(;;)nosdk_uart_pump();}
    LittleFS.mkdir("/t0");LittleFS.mkdir("/p0");
    if(!oracle::init()){printf("[PC] oracle init failed\n");for(;;)nosdk_uart_pump();}
  }else if(!LittleFS.mountOnly()){
    Verdict v;v.pass=false;v.code=F_MOUNT;
    oracle::set(oracle::ID_BOOTS,oracle::get(oracle::ID_BOOTS)+1);
    latchFail(v);
  }
  regionstore::ensureCache();
  scratch=new(std::nothrow) lab::sol_eof::Scratch();
  r6e=new(std::nothrow) lab::sol_eof::Store(scratch);
  if(!scratch||!r6e){printf("[PC] out of memory\n");for(;;)nosdk_uart_pump();}

  if(haveOracle&&oracle::get(oracle::ID_FAIL))haltFail();

  uint32_t ack[2]={oracle::get(oracle::ID_ACK0),oracle::get(oracle::ID_ACK1)};
  // What was in flight when the power went away (statistics only, never used for the verdict).
  if(!firstBoot){
    bool idle=true;
    for(unsigned s=0;s<2;++s){
      if(oracle::get(oracle::ID_BEGIN0+s)>ack[s]){oracle::set(oracle::ID_CUT_ED0+s,oracle::get(oracle::ID_CUT_ED0+s)+1);idle=false;}
      if(oracle::get(oracle::ID_CB0+s)>oracle::get(oracle::ID_CE0+s)){oracle::set(oracle::ID_CUT_CP0+s,oracle::get(oracle::ID_CUT_CP0+s)+1);idle=false;}
    }
    if(idle)oracle::set(oracle::ID_CUT_IDLE,oracle::get(oracle::ID_CUT_IDLE)+1);
  }
  coldAll();
  for(unsigned s=0;s<2;++s){
    const uint32_t tv=millis();
    Verdict v=verifyStore(s,ack[s]);
    printf("[PC] verified %s in %u ms\n",NAME[s],(unsigned)(millis()-tv));
    if(s==0){
      const auto avg=[](unsigned i){return (unsigned)(scanCount[i]?scanUs[i]/scanCount[i]:0);};
      printf("[PC] R55 store reads: dirty log %u x %u us, snapshot %u x %u us, backup %u x %u us, absent %u x %u us\n",
        (unsigned)scanCount[1],avg(1),(unsigned)scanCount[2],avg(2),(unsigned)scanCount[3],avg(3),(unsigned)scanCount[0],avg(0));
    }
    if(!v.pass){oracle::set(oracle::ID_BOOTS,oracle::get(oracle::ID_BOOTS)+1);latchFail(v);}
  }
  oracle::set(oracle::ID_BOOTS,oracle::get(oracle::ID_BOOTS)+1);
  oracle::set(oracle::ID_PASSES,oracle::get(oracle::ID_PASSES)+1);
  printf("[PC] VERIFY PASS (%u ms)\n",(unsigned)(millis()-t0));
  statusLine("boot");
  blinkN(3,300,200);

  // Work forever: alternate R55 and R6E1 edits, compact now and then, finish compactions a cut interrupted.
  uint8_t dirty[2]={0xFF,0xFF};
  uint32_t n[2]={ack[0],ack[1]};
  bool resume[2]={oracle::get(oracle::ID_CB0)>oracle::get(oracle::ID_CE0),oracle::get(oracle::ID_CB1)>oracle::get(oracle::ID_CE1)};
  // R6E1's compact() refuses while only the .bak exists (a cut between its two renames); its next append() restores the
  // file. So a refused resume gets one more try after the next edit, and only a second refusal is a FAIL.
  bool resumeRetried[2]={false,false};
  uint32_t tick=0;
  // Due point comes from persisted state, so frequent cuts cannot keep postponing compaction.
  uint32_t nextDue[2]={oracle::get(oracle::ID_LASTC0)+compactInterval(0,oracle::get(oracle::ID_CB0)),oracle::get(oracle::ID_LASTC1)+compactInterval(1,oracle::get(oracle::ID_CB1))};
  for(;;){
    for(unsigned s=0;s<2;++s){
      if(resume[s]){
        resume[s]=false;
        if(compactStore(s,dirty[s]))oracle::set(oracle::ID_CE0+s,oracle::get(oracle::ID_CB0+s));
        else if(s==1&&!resumeRetried[s]){
          resume[s]=resumeRetried[s]=true;
          printf("[PC] R6E1 compaction refused after a cut (file present=%d, .bak present=%d); retrying after the next edit\n",
            (int)platformExists("/p0/r6e.dat"),(int)platformExists("/p0/r6e.dat.bak"));
        }else{Verdict v;v.pass=false;v.store=s;v.code=F_REFUSED;v.expectedN=n[s];latchFail(v);}
      }
      const uint32_t e=n[s]+1;
      const unsigned L=keyOf(s,e);
      Raw raw;valueOf(s,e,L,raw);
      oracle::set(oracle::ID_BEGIN0+s,e);
      char p[96],d[96];unsigned k;keyPath(s,L,p,k);
      if(s==0)regionstore::variant(d,p,"_dirty.r55");
      const uint32_t before=fileSize(s==0?d:p);
      if(!writeKey(s,L,raw)){Verdict v;v.pass=false;v.store=s;v.key=L;v.code=F_REFUSED;v.expectedN=e;latchFail(v);}
      if(PC_PLANT==int(s)+1&&e==plantEdit(s)){
        // Planted fault: the store acknowledged, then the edit disappears behind its back.
        plantTruncate(s,L,before);
        printf("[PC] PLANTED fault: edit %u of %s dropped after acknowledgement\n",(unsigned)e,NAME[s]);
      }
      if(s==0){const uint32_t after=fileSize(d);if(after/4096!=before/4096)oracle::set(oracle::ID_XSEG0,oracle::get(oracle::ID_XSEG0)+1);}
      n[s]=e;dirty[s]|=fileOf(s,L);
      oracle::set(oracle::ID_ACK0+s,e);
      if(oracle::ioError){Verdict v;v.pass=false;v.code=F_ORACLE;latchFail(v);}
      if(e>=nextDue[s]||(PC_PLANT&&e==plantEdit(s)+1)){
        // Compaction roughly every 40 edits per store.
        const uint32_t c=oracle::get(oracle::ID_CB0+s)+1;
        oracle::set(oracle::ID_CB0+s,c);oracle::set(oracle::ID_LASTC0+s,e);
        if(!compactStore(s,dirty[s])){Verdict v;v.pass=false;v.store=s;v.code=F_REFUSED;v.expectedN=e;latchFail(v);}
        oracle::set(oracle::ID_CE0+s,c);dirty[s]=0;nextDue[s]=e+compactInterval(s,c);
      }
    }
    if((++tick&7)==0)led(((tick>>3)&1)!=0);
    if((tick%50)==0){printf("[PC] work R55 n=%u R6E1 n=%u\n",(unsigned)n[0],(unsigned)n[1]);}
    nosdk_uart_pump();
    if(serialWipe())wipeAndRestart();
  }
}
extern "C" void loop(){nosdk_uart_pump();}
