#pragma once
// Research-only serialized checkpoint candidates. This is not an authoritative
// storage format or crash-recovery implementation. All offsets are absolute file
// positions of complete R55 records; key order is always ascending.
#include <array>
#include <vector>
#include <cstdint>
#include <algorithm>
#include <limits>
namespace r55segment {
using Index=std::array<uint32_t,64>;
static constexpr unsigned HEADER=16, FILE_HEADER=16;
enum class Policy { FULL32, ABS16_32, BYTE_ADAPT, BIT_ADAPT };
struct Format {
 bool sparse=false,relative=false;
 unsigned width=32,bytes=0,count=64;
 uint32_t base=0;
};
static unsigned bits(uint32_t q){
 unsigned w=1;while(q>>=1)++w;return w;
}
static Format choose(const Index& idx,Policy policy){
 unsigned n=0;uint32_t lo=UINT32_MAX,hi=0;
 for(uint32_t o:idx)if(o){++n;lo=std::min(lo,o);hi=std::max(hi,o);}
 Format best;best.bytes=UINT32_MAX;
 for(bool sparse:{false,true})for(bool relative:{false,true}){
   if(policy==Policy::FULL32&&(sparse||relative))continue;
   if(policy==Policy::ABS16_32&&relative)continue;
   if(relative&&(!n||lo==0))continue;
   uint32_t base=relative?lo:0;
   uint32_t max=hi?(relative?hi-base+1:hi):0;
   unsigned width=bits(max);
   if(policy==Policy::FULL32)width=32;
   else if(policy==Policy::ABS16_32)width=width<=16?16:32;
   else if(policy==Policy::BYTE_ADAPT)width=(width+7)&~7U;
   unsigned count=sparse?n:64;
   unsigned bytes=HEADER+(sparse?8:0)+(relative?4:0)+(count*width+7)/8;
   // Ties favor direct, byte-aligned and complete index modes (candidate order).
   if(bytes<best.bytes)best={sparse,relative,width,bytes,count,base};
 }
 return best;
}
static void put32(std::vector<uint8_t>& b,unsigned x,uint32_t v){for(unsigned i=0;i<4;i++)b[x+i]=uint8_t(v>>(8*i));}
static uint32_t get32(const std::vector<uint8_t>& b,unsigned x){uint32_t v=0;for(unsigned i=0;i<4;i++)v|=uint32_t(b[x+i])<<(8*i);return v;}
static uint32_t crc32(const std::vector<uint8_t>& b){
 uint32_t c=~0U;for(unsigned i=0;i<b.size();++i){
   if(i>=12&&i<16)continue;c^=b[i];
   for(unsigned j=0;j<8;j++)c=(c>>1)^((0U-(c&1U))&0xedb88320U);
 }
 return ~c;
}
// Header: magic 4 / version 1 / mode 1 / payload length 2 / previous
// committed record end 4 / CRC32 4 (illustrative, not durable transaction).
static std::vector<uint8_t> encode(const Index& idx,uint32_t covered,Policy policy,Format* selected=nullptr){
 Format f=choose(idx,policy);if(selected)*selected=f;
 std::vector<uint8_t> out(f.bytes,0);
 out[0]='R';out[1]='5';out[2]='C';out[3]='P';out[4]=1;
 out[5]=uint8_t((f.width-1)|(f.sparse?0x80:0)|(f.relative?0x40:0));
 unsigned payload=out.size()-HEADER;out[6]=uint8_t(payload);out[7]=uint8_t(payload>>8);
 put32(out,8,covered);
 unsigned pos=HEADER;
 if(f.relative){put32(out,pos,f.base);pos+=4;}
 if(f.sparse){for(unsigned i=0;i<64;i++)if(idx[i])out[pos+(i>>3)]|=uint8_t(1U<<(i&7));pos+=8;}
 unsigned cursor=pos*8;
 for(uint32_t o:idx){
   if(f.sparse&&!o)continue;
   uint32_t value=o?(f.relative?o-f.base+1:o):0;
   for(unsigned i=0;i<f.width;i++,cursor++)if((value>>i)&1U)out[cursor>>3]|=uint8_t(1U<<(cursor&7));
 }
 put32(out,12,crc32(out));return out;
}
static bool decode(const std::vector<uint8_t>& in,uint32_t segmentStart,Index& result){
 if(in.size()<HEADER||in[0]!='R'||in[1]!='5'||in[2]!='C'||in[3]!='P'||in[4]!=1||(in[5]&0x20))return false;
 unsigned width=(in[5]&31)+1;bool sparse=(in[5]&0x80)!=0,relative=(in[5]&0x40)!=0;
 if(HEADER+unsigned(in[6])+(unsigned(in[7])<<8)!=in.size()||get32(in,12)!=crc32(in))return false;
 uint32_t covered=get32(in,8);if(covered>segmentStart||covered<FILE_HEADER)return false;
 unsigned p=HEADER;uint32_t base=0;
 if(relative){if(in.size()<p+4)return false;base=get32(in,p);p+=4;if(!base||base>=covered)return false;}
 uint64_t presence=~uint64_t(0);
 if(sparse){if(in.size()<p+8)return false;presence=0;for(unsigned i=0;i<8;i++)presence|=uint64_t(in[p+i])<<(8*i);p+=8;}
 unsigned count=__builtin_popcountll(presence),nbits=count*width;
 if(p+(nbits+7)/8!=in.size())return false;
 if((nbits&7U)&&((in.back()>>(nbits&7U))!=0))return false; // canonical padding
 Index out={};unsigned cursor=p*8;
 for(unsigned key=0;key<64;key++){
   if(!((presence>>key)&1))continue;
   uint32_t v=0;for(unsigned i=0;i<width;i++,cursor++)v|=uint32_t((in[cursor>>3]>>(cursor&7U))&1U)<<i;
   if(!v){if(sparse)return false;continue;}
   if(relative){uint64_t absolute=uint64_t(base)+v-1;if(absolute>UINT32_MAX)return false;v=uint32_t(absolute);}
   if(v<FILE_HEADER||v>=covered)return false;out[key]=v;
 }
 result=out;return true;
}
}
