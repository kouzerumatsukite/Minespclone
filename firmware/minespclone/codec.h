#pragma once
#include <stdint.h>
// 01/10: payload bytes minus one; 11: repeated voxels minus one, then material.
// 00 reserved. Each chunk resets LRU to 0..15. Raw low nibble first.
namespace voxelcodec {
static inline unsigned touch(uint8_t* l,unsigned v){unsigned i=0;while(l[i]!=v)++i;for(unsigned j=i;j;j--)l[j]=l[j-1];l[0]=v;return i;}
static inline unsigned get(const uint8_t*p,unsigned i){return (p[i/2]>>(4*(i&1)))&15;}
static inline void put(uint8_t*p,unsigned i,unsigned v){if(i&1)p[i/2]|=v<<4;else p[i/2]=v;}
// Caller provides 260 bytes. Greedy LRU runs grouped into <=64-byte streams.
static unsigned encode(const uint8_t* raw,uint8_t* out,void (*yieldFn)()=nullptr){
 uint8_t l[16];for(unsigned i=0;i<16;i++)l[i]=i;
 unsigned p=0,n=0,head=0,count=0,stream=0;
 unsigned nextYield=64;
 while(p<512){
  unsigned v=get(raw,p),run=1;while(run<64&&p+run<512&&get(raw,p+run)==v)++run;
  if(run>=8){if(n+2>260)goto fallback;out[n++]=0xc0|(run-1);out[n++]=v;touch(l,v);p+=run;count=0;if(yieldFn&&p>=nextYield){yieldFn();nextYield=((p/64U)+1U)*64U;}continue;}
  uint8_t tmp[16];for(unsigned i=0;i<16;i++)tmp[i]=l[i];unsigned a[6],lim=512-p<6?512-p:6;for(unsigned j=0;j<lim;j++)a[j]=touch(tmp,get(raw,p+j));
  unsigned k=1,b=0x80|a[0];for(unsigned j=2;j<=lim;j++){unsigned max= j==2?8:j==3?4:2;bool ok=true;for(unsigned t=0;t<j;t++)if(a[t]>=max)ok=false;if(ok){k=j;b=j==2?0:j==3?0x40:j==4?0x90:j==5?0xa0:0xc0;unsigned bits=j==2?3:j==3?2:1;for(unsigned t=0;t<j;t++)b|=a[t]<<(bits*(j-1-t));}}
  unsigned mode=0x40;if(k<=2&&lim>=2){mode=0x80;k=2;b=get(raw,p)|(get(raw,p+1)<<4);}
  if(!count||count==64||stream!=mode){if(n+2>260)goto fallback;head=n++;count=0;stream=mode;}else if(n+1>260)goto fallback;
  out[n++]=b;out[head]=mode|count++;for(unsigned j=0;j<k;j++)touch(l,get(raw,p++));
  if(yieldFn&&p>=nextYield){yieldFn();nextYield=((p/64U)+1U)*64U;}
 }
 return n;
 fallback: for(unsigned i=0;i<4;i++){out[i*65]=0xbf;for(unsigned j=0;j<64;j++){out[i*65+1+j]=raw[i*64+j];if(yieldFn&&((i*64U+j+1U)&63U)==0)yieldFn();}}return 260;
}
static bool decode(const uint8_t* in,unsigned n,uint8_t* raw,unsigned* counts=nullptr,void (*yieldFn)()=nullptr){
 uint8_t l[16];for(unsigned i=0;i<16;i++)l[i]=i;unsigned p=0,j=0;
 if(counts)for(unsigned i=0;i<3;i++)counts[i]=0;
 unsigned nextYield=64;
 while(j<n){unsigned h=in[j++],len=(h&63)+1,mode=h>>6;if(!mode)return false;
 if(mode==3){if(j>=n||in[j]>15||len>512-p)return false;unsigned v=in[j++];touch(l,v);for(unsigned t=0;t<len;t++){put(raw,p++,v);if(yieldFn&&p>=nextYield){yieldFn();nextYield=((p/64U)+1U)*64U;}}if(counts)counts[2]+=len;continue;}
 if(len>n-j)return false;
 for(unsigned t=0;t<len;t++){unsigned b=in[j++];if(mode==2){if(p+2>512)return false;for(unsigned k=0;k<2;k++){unsigned v=(b>>(4*k))&15;touch(l,v);put(raw,p++,v);}if(yieldFn&&p>=nextYield){yieldFn();nextYield=((p/64U)+1U)*64U;}if(counts)counts[1]+=2;continue;}
 unsigned k,bits;if(b<64){k=2;bits=3;}else if(b<128){k=3;bits=2;}else if(b<144){k=1;bits=4;}else if(b<160){k=4;bits=1;}else if(b<192){k=5;bits=1;}else{k=6;bits=1;}
 if(k>512-p)return false;for(unsigned i=0;i<k;i++){unsigned v=l[(b>>(bits*(k-1-i)))&((1u<<bits)-1)];touch(l,v);put(raw,p++,v);}if(yieldFn&&p>=nextYield){yieldFn();nextYield=((p/64U)+1U)*64U;}if(counts)counts[0]+=k;
 }
 }return p==512;
}
}

// R55 record wire format. No file or platform dependencies.
// Keep the existing regionstore names for source compatibility.
namespace regionstore {
static uint32_t checksum(unsigned k,const uint8_t* p,unsigned n,void (*yieldFn)()=nullptr){uint32_t h=(2166136261u^k)*16777619u;h=(h^n)*16777619u;for(unsigned i=0;i<n;++i){h=(h^p[i])*16777619u;if(yieldFn&&((i+1U)&63U)==0)yieldFn();}return h;}
static uint32_t read32(const uint8_t*p){return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
static void put32(uint8_t*p,uint32_t v){for(unsigned i=0;i<4;++i)p[i]=v>>(8*i);}
struct Record {uint8_t h[10],buf[260];unsigned n;};
static inline void readRecordLength(Record& r){r.n=unsigned(r.h[4])|(unsigned(r.h[5])<<8);}
static inline bool validRecordHeader(const Record& r){return r.h[0]=='M'&&r.h[1]=='R'&&r.h[2]<64&&r.h[3]==1&&r.n<=260;}
static inline void encodeRecord(Record& r,unsigned k,const uint8_t* raw,void (*yieldFn)()=nullptr){r.n=raw?voxelcodec::encode(raw,r.buf,yieldFn):0;r.h[0]='M';r.h[1]='R';r.h[2]=k;r.h[3]=1;r.h[4]=r.n;r.h[5]=r.n>>8;put32(r.h+6,checksum(k,r.buf,r.n,yieldFn));}
}
