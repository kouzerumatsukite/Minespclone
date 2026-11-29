#pragma once
// Region log: 4x4 horizontal columns, four vertical slices. Each record is
// [magic(2), local key(1), version(1), payload length LE(2), checksum LE(4), payload].
// Zero-length payload explicitly records air. Only edited subchunks are stored.
namespace regionstore {
static unsigned key(int32_t x,int y,int32_t z){return ((uint32_t(z)&3)*4+(uint32_t(x)&3))*4+y;}
static int32_t regionCoord(int32_t v){return v>=0?v/4:-1-(-(v+1))/4;}
static void path(char* p,size_t n,unsigned world,int32_t x,int32_t z){snprintf(p,n,"/w%u/r_%ld_%ld.r54",world,(long)regionCoord(x),(long)regionCoord(z));}
static uint32_t checksum(unsigned k,const uint8_t* p,unsigned n){uint32_t h=(2166136261u^k)*16777619u;h=(h^n)*16777619u;for(unsigned i=0;i<n;++i)h=(h^p[i])*16777619u;return h;}
static uint32_t read32(const uint8_t*p){return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
// Return -1 for I/O/corruption, 0 for absent, 1 for saved voxels (including air).
// Read every header, skip other payloads. Validate matching records before use.
static int scan(const char* p,unsigned k,uint8_t* raw){
 if(!platformExists(p))return 0;
 PlatformFile f=platformOpen(p,"r");if(!f)return -1;
 size_t remaining=f.size();int found=0;uint8_t h[10],buf[260];
 while(remaining){
  if(remaining<10||f.read(h,10)!=10){found=-1;break;}remaining-=10;
  unsigned n=unsigned(h[4])|(unsigned(h[5])<<8);
  if(h[0]!='M'||h[1]!='R'||h[2]>=64||h[3]!=1||n>260||n>remaining){found=-1;break;}
  if(h[2]==k){if(f.read(buf,n)!=n||checksum(k,buf,n)!=read32(h+6)){found=-1;break;}
   if(raw){if(!n)memset(raw,0,256);else if(!voxelcodec::decode(buf,n,raw)){found=-1;break;}}found=1;
  }else if(n&&!f.seek(n,PLATFORM_SEEK_CUR)){found=-1;break;}
  remaining-=n;
 }
 f.close();return found;
}
static bool append(const char* p,unsigned k,const uint8_t* raw){
 // Refuse appending behind malformed/truncated records. No silent overwrite.
 if(scan(p,k,nullptr)<0)return false;
 uint8_t buf[260],h[10]={'M','R',uint8_t(k),1,0,0,0,0,0,0};
 unsigned n=raw?voxelcodec::encode(raw,buf):0;h[4]=n;h[5]=n>>8;uint32_t c=checksum(k,buf,n);for(unsigned i=0;i<4;++i)h[6+i]=c>>(8*i);
 PlatformFile f=platformOpen(p,"a");if(!f)return false;
 bool ok=f.write(h,10)==10 && (!n||f.write(buf,n)==n);return platformFinishWrite(f)&&ok;
}
}
