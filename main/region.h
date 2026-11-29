#pragma once
// Indexed immutable snapshots and append-only gameplay overlays.
namespace regionstore {
static unsigned key(int32_t x,int y,int32_t z){return ((uint32_t(z)&3)*4+(uint32_t(x)&3))*4+y;}
static int32_t regionCoord(int32_t v){return v>=0?v/4:-1-(-(v+1))/4;}
static void path(char* p,size_t n,unsigned world,int32_t x,int32_t z){snprintf(p,n,"/w%u/r_%ld_%ld.r55",world,(long)regionCoord(x),(long)regionCoord(z));}
static uint32_t checksum(unsigned k,const uint8_t* p,unsigned n){uint32_t h=(2166136261u^k)*16777619u;h=(h^n)*16777619u;for(unsigned i=0;i<n;++i)h=(h^p[i])*16777619u;return h;}
static uint32_t read32(const uint8_t*p){return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
static void put32(uint8_t*p,uint32_t v){for(unsigned i=0;i<4;++i)p[i]=v>>(8*i);}
static void variant(char* out,const char* p,const char* suffix){size_t i=0;while(p[i]&&p[i]!='.') {out[i]=p[i];++i;}while(*suffix)out[i++]=*suffix++;out[i]=0;}
struct Record {uint8_t h[10],buf[260];unsigned n;};
static bool readRecord(PlatformFile& f,Record& r){if(f.read(r.h,10)!=10)return false;r.n=unsigned(r.h[4])|(unsigned(r.h[5])<<8);return r.h[0]=='M'&&r.h[1]=='R'&&r.h[2]<64&&r.h[3]==1&&r.n<=260&&f.read(r.buf,r.n)==r.n&&checksum(r.h[2],r.buf,r.n)==read32(r.h+6);}
static bool decode(const Record& r,uint8_t* raw){if(!r.n){memset(raw,0,256);return true;}return voxelcodec::decode(r.buf,r.n,raw);}
// Dirty lookup retains the last valid matching record before a malformed tail.
// Only a short final header or a well-formed header with a short payload
// is automatically recoverable. A complete invalid record is not discarded.
static int dirtyLookup(const char* p,unsigned k,Record& out,bool* clean=nullptr,bool* torn=nullptr){
 if(clean)*clean=true;if(torn)*torn=false;
 if(!platformExists(p))return 0;
 PlatformFile f=platformOpen(p,"r");if(!f){if(clean)*clean=false;return -1;}
 const size_t end=f.size();size_t pos=0;int found=0;Record r;
 while(pos<end){
  size_t remaining=end-pos;
  bool shortTail=remaining<10;
  bool ok=false;
  if(!shortTail&&f.read(r.h,10)==10){
   r.n=unsigned(r.h[4])|(unsigned(r.h[5])<<8);
   bool header=r.h[0]=='M'&&r.h[1]=='R'&&r.h[2]<64&&r.h[3]==1&&r.n<=260;
   if(header){shortTail=remaining-10<r.n;
    if(!shortTail)ok=f.read(r.buf,r.n)==r.n&&checksum(r.h[2],r.buf,r.n)==read32(r.h+6);
   }
  }
  if(!ok){if(clean)*clean=false;if(torn)*torn=shortTail;break;}
  pos+=10+r.n;if(r.h[2]==k){out=r;found=1;}platformYield();
 }
 f.close();return found;
}
static const unsigned HEAD=260;
static int snapshotLookup(const char* p,unsigned k,Record& r){if(!platformExists(p))return 0;PlatformFile f=platformOpen(p,"r");if(!f)return -1;uint8_t h[4];int result=-1;if(f.read(h,4)==4&&read32(h)==0x3535524dU&&f.size()>=HEAD&&f.seek(k*4,PLATFORM_SEEK_CUR)&&f.read(h,4)==4){uint32_t off=read32(h);if(!off)result=0;else if(off>=HEAD&&off<=f.size()&&f.seek(off-8-k*4,PLATFORM_SEEK_CUR)&&readRecord(f,r)&&r.h[2]==k)result=1;}f.close();return result;}
static int baseLookup(const char* p,unsigned k,Record& r){int s=snapshotLookup(p,k,r);if(s>=0&&platformExists(p))return s;char bak[64];variant(bak,p,"_bak.r55");return platformExists(bak)?snapshotLookup(bak,k,r):s;}
static int scan(const char* p,unsigned k,uint8_t* raw){char d[64];variant(d,p,"_dirty.r55");Record r;int s=dirtyLookup(d,k,r);if(s==1&&(!raw||decode(r,raw)))return 1;s=baseLookup(p,k,r);if(s==1&&raw&&!decode(r,raw))return -1;return s;}
static bool compact(const char* p);
static bool append(const char* p,unsigned k,const uint8_t* raw){char d[64];variant(d,p,"_dirty.r55");Record r;bool clean,torn;dirtyLookup(d,k,r,&clean,&torn);if(!clean&&(!torn||!compact(p)))return false;r.n=raw?voxelcodec::encode(raw,r.buf):0;r.h[0]='M';r.h[1]='R';r.h[2]=k;r.h[3]=1;r.h[4]=r.n;r.h[5]=r.n>>8;put32(r.h+6,checksum(k,r.buf,r.n));PlatformFile f=platformOpen(d,"a");if(!f)return false;bool ok=f.write(r.h,10)==10&&(!r.n||f.write(r.buf,r.n)==r.n);return platformFinishWrite(f)&&ok;}
static int latest(const char* p,const char* d,unsigned k,Record& r){bool clean,torn;int s=dirtyLookup(d,k,r,&clean,&torn);if(!clean&&!torn)return -1;return s==1?s:baseLookup(p,k,r);}
static bool compact(const char* p){char d[64],tmp[64],bak[64];variant(d,p,"_dirty.r55");variant(tmp,p,"_temp.r55");variant(bak,p,"_bak.r55");if(!platformExists(d))return true;
 // If interrupted after moving the previous snapshot, recover it before retrying.
 if(!platformExists(p)&&platformExists(bak)&&!platformRename(bak,p))return false;
 uint8_t table[HEAD];memset(table,0,sizeof(table));put32(table,0x3535524dU);uint32_t pos=HEAD;Record r;uint8_t raw[256];
 for(unsigned k=0;k<64;++k){int s=latest(p,d,k,r);if(s<0||(s==1&&!decode(r,raw)))return false;if(s==1){put32(table+4+k*4,pos);pos+=10+r.n;}}
 PlatformFile f=platformOpen(tmp,"w");if(!f)return false;bool ok=f.write(table,HEAD)==HEAD;
 for(unsigned k=0;k<64&&ok;++k){int s=latest(p,d,k,r);if(s<0)ok=false;else if(s==1)ok=f.write(r.h,10)==10&&(!r.n||f.write(r.buf,r.n)==r.n);platformYield();}if(!platformFinishWrite(f)||!ok)return false;
 for(unsigned k=0;k<64;++k){int s=snapshotLookup(tmp,k,r);if(s<0||s!=int(read32(table+4+k*4)!=0)||(s==1&&!decode(r,raw)))return false;}
 if(platformExists(p)){
  if(platformExists(bak)){
   // A stale backup must never cause removal of a newer primary.
   for(unsigned k=0;k<64;++k){int s=snapshotLookup(p,k,r);if(s<0||(s==1&&!decode(r,raw)))return false;}
   if(!platformRemove(bak))return false;
  }
  if(!platformRename(p,bak))return false;
 }
 if(!platformRename(tmp,p)){if(!platformExists(p)&&platformExists(bak))platformRename(bak,p);return false;}
 if(!platformRemove(d))return false;
 if(platformExists(bak))platformRemove(bak);return true;
}
static bool compactWorld(const char* dir){char p[64];while(platformNextDirty(dir,p,sizeof(p))){ // adapter returns base snapshot path
 if(!compact(p))return false;platformYield();}return true;}
}
