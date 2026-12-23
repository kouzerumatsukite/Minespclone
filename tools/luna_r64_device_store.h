// Device port of the isolated #142 store. Keep the direct snapshot and sorted index identical.
enum Layout { R55, Full, Sorted, Bitmap };
struct Index {
 char path[64]={};
 void* mem=nullptr;
 unsigned cap=0,n=0,end=0,age=0;
 bool valid=false;
 Layout layout=Full;
 size_t bytes(unsigned c)const{
  if(layout==Full)return 1024;
  if(layout==Sorted)return ((c+3)&~3U)+4*c;
  return 40+4*c;
 }
 uint8_t* data(){return static_cast<uint8_t*>(mem);}
 uint32_t* offsets(){return reinterpret_cast<uint32_t*>(data()+(layout==Full?0:layout==Sorted?((cap+3)&~3U):40));}
 uint32_t* bits(){return reinterpret_cast<uint32_t*>(data());}
 unsigned rank(unsigned k){
  if(layout==Sorted){unsigned i=0;while(i<n&&data()[i]<k)++i;return i;}
  unsigned w=k>>5,b=k&31;uint32_t mask=b?((1U<<b)-1):0;
  return data()[32+w]+__builtin_popcount(bits()[w]&mask);
 }
 void grow(unsigned want){
  assert(want<=256);
  if(layout==Full){if(mem)return;cap=256;mem=alloc.takeIndex(bytes(cap));memset(mem,0,bytes(cap));return;}
  if(want<=cap)return;
  unsigned nc=cap?lmin(256U,cap*2):1;
  while(nc<want)nc=lmin(256U,nc*2);
  ++io.growths;size_t oldBytes=mem?bytes(cap):0;void*old=mem;unsigned oc=cap;
  mem=nullptr;cap=nc;mem=alloc.takeIndex(bytes(cap));memset(mem,0,bytes(cap));
  if(old){
   auto*o=static_cast<uint8_t*>(old);
   if(layout==Sorted){memcpy(data(),o,n);memcpy(offsets(),o+((oc+3)&~3U),4*n);}
   else {memcpy(data(),o,40);memcpy(offsets(),o+40,4*n);}
   alloc.dropIndex(old,oldBytes);
  }
 }
 uint32_t lookup(unsigned k){
  assert(k<256);if(!mem)return 0;
  if(layout==Full)return offsets()[k];
  unsigned i=rank(k);
  bool has=layout==Sorted?(i<n&&data()[i]==k):((bits()[k>>5]>>(k&31))&1);
  return has?offsets()[i]:0;
 }
 void insert(unsigned k,uint32_t off){
  assert(k<256);
  if(mem&&lookup(k)){++io.replaces;offsets()[layout==Full?k:rank(k)]=off;return;}
  grow(layout==Full?256:n+1);
  if(layout==Full){if(!offsets()[k])++n;offsets()[k]=off;return;}
  unsigned i=rank(k);
  bool has=layout==Sorted?(i<n&&data()[i]==k):((bits()[k>>5]>>(k&31))&1);
  if(!has){
   io.shifts+=n-i;memmove(offsets()+i+1,offsets()+i,4*(n-i));
   if(layout==Sorted){memmove(data()+i+1,data()+i,n-i);data()[i]=k;}
   else {bits()[k>>5]|=1U<<(k&31);for(unsigned w=(k>>5)+1;w<8;++w){++data()[32+w];++io.prefix;}}
   ++n;
  }
  offsets()[i]=off;
 }
 void clear(){if(mem)alloc.dropIndex(mem,bytes(cap));mem=nullptr;cap=n=end=age=0;valid=false;path[0]=0;}
};
enum Snapshot { Direct, Page, Table };
struct Store {
 Layout layout; Snapshot snap; int interval; unsigned entries;
 Index* cache=nullptr;unsigned age=0,edits=0;int crash=0;
 Store(Layout l,Snapshot s=Direct,int c=0,unsigned e=2):layout(l),snap(s),interval(c),entries(e){
  if(l!=R55){cache=static_cast<Index*>(alloc.takeIndex(entries*sizeof(Index)));
   for(unsigned i=0;i<entries;++i){new(cache+i) Index{};cache[i].layout=l;}}
 }
 ~Store(){if(cache){for(unsigned i=0;i<entries;++i)cache[i].clear();alloc.dropIndex(cache,entries*sizeof(Index));}}
 void reset(){if(cache)for(unsigned i=0;i<entries;++i)cache[i].clear();age=edits=0;}
 bool readCheckpoint(const char*p, unsigned logSize, uint32_t &end,uint32_t*offs,int&slot){
  end=0;slot=-1;Buffer b(1036),best(1036);
  for(int i=0;i<2;++i){char cp[96];variant(cp,p,i?"_ck1.r64":"_ck0.r64");
   if(!measuredExists(cp))continue;
   auto f=measuredOpen(cp,"r");if(!f)continue;
   bool ok=measuredRead(f,b,1036,cp)==1036;measuredClose(f,cp);
   if(!ok||get(b)!=0x314b4352U||get(b+4)>logSize||
      regionstore::checksum(0x64,b,1032)!=get(b+1032))continue;
   unsigned e=get(b+4);if(e>=end){end=e;slot=i;memcpy(best,b,1036);}
  }
  if(slot>=0){for(unsigned k=0;k<256;++k)offs[k]=get(best+8+4*k);return true;}return false;
 }
 Index& index(const char*p){
  ++age;Index*e=nullptr;
  for(unsigned i=0;i<entries;++i)if(cache[i].valid&&!strcmp(cache[i].path,p)){cache[i].age=age;return cache[i];}
  ++io.misses;
  for(unsigned i=0;i<entries;++i)if(!cache[i].valid){e=&cache[i];break;}
  if(!e){e=&cache[0];for(unsigned i=1;i<entries;++i)if(cache[i].age<e->age)e=&cache[i];}
  e->clear();e->layout=layout;strncpy(e->path,p,63);e->age=age;e->valid=true;
  char log[96];variant(log,p,"_dirty.r64");
  if(!measuredExists(log))return *e;
  auto f=measuredOpen(log,"r");if(!f){e->valid=false;return *e;}unsigned size=measuredSize(f,log),start=0;
  if(interval){
   Buffer temp(1024);memset(temp,0,1024);auto*offs=reinterpret_cast<uint32_t*>(temp.p);int slot=-1;
   if(readCheckpoint(p,size,start,offs,slot)){
    for(unsigned k=0;k<256;++k)if(offs[k])e->insert(k,offs[k]);
   }
  }
  assert(measuredSeek(f,start,0,log));unsigned pos=start;Rec r;
  while(pos<size){int s=readRec(f,r,log,true);if(s==-2)break;
   if(s!=1){e->valid=false;measuredClose(f,log);return *e;}
   e->insert(r.h[2],pos+1);pos+=10+r.n;++io.scanned;
  }
  e->end=pos;measuredClose(f,log);return *e;
 }
 int snapshot(const char*p,unsigned k,Rec&r,Snapshot how){
  if(!measuredExists(p))return 0;
  auto f=measuredOpen(p,"r");if(!f)return -1;
  uint8_t magic[4];int result=-1;
  if(measuredRead(f,magic,4,p)==4&&get(magic)==MAGIC&&measuredSize(f,p)>=HEAD){
   unsigned start=how==Direct?k*4:how==Page?(k>>6)*256:0;
   unsigned len=how==Direct?4:how==Page?256:1024;
   Buffer h(len);
   if(measuredSeek(f,4+start,0,p)&&measuredRead(f,h,len,p)==(int)len){
    unsigned off=get(h.p+4*((k*4-start)/4));
    if(!off)result=0;
    else if(off>=HEAD&&measuredSeek(f,off,0,p)&&readRec(f,r,p)==1&&r.h[2]==k)result=1;
   }
  }
  measuredClose(f,p);return result;
 }
 int read(const char*p,unsigned k,Raw&raw){
  Index&e=index(p);if(!e.valid)return -1;unsigned off=e.lookup(k);Rec r;int result=0;
  if(off){
   char log[96];variant(log,p,"_dirty.r64");auto f=measuredOpen(log,"r");if(!f)return -1;
   result=measuredSeek(f,off-1,0,log)&&readRec(f,r,log)==1&&r.h[2]==k?1:-1;
   measuredClose(f,log);
  }else{
   result=snapshot(p,k,r,snap);
   if(result==0&&!measuredExists(p)){
    char bak[96];variant(bak,p,"_bak.r64");result=snapshot(bak,k,r,snap);
   }
  }
  if(result==1&&!regionstore::decode(r,raw.data()))return -1;
  return result;
 }
 bool checkpoint(const char*p,Index&e){
  ++io.checkpoint;Buffer b(1036);memset(b,0,1036);put(b,0x314b4352U);put(b+4,e.end);
  for(unsigned k=0;k<256;++k)put(b+8+4*k,e.lookup(k));
  put(b+1032,regionstore::checksum(0x64,b,1032));
  char a[96],c[96],tmp[96];variant(a,p,"_ck0.r64");variant(c,p,"_ck1.r64");variant(tmp,p,"_cktmp.r64");
  // Publish into the older slot, preserving the last valid checkpoint.
  char log[96];variant(log,p,"_dirty.r64");unsigned end=0;int slot=-1;Buffer tmpOff(1024);auto*offs=reinterpret_cast<uint32_t*>(tmpOff.p);
  readCheckpoint(p,e.end,end,offs,slot);
  const char*dst=slot==0?c:a;
  auto f=measuredOpen(tmp,"w");if(!f)return false;
  bool ok=measuredWrite(f,b,1036,tmp)==1036;
  ok=measuredFinish(f,tmp)&&ok;if(!ok)return false;
  if(crash==3)return false;
  if(measuredExists(dst)&&!measuredRemove(dst))return false;
  if(!measuredRename(tmp,dst))return false;
  return true;
 }
 bool append(const char*p,unsigned k,const Raw&raw,bool maintenance=true){
  Index&e=index(p);if(!e.valid)return false;char log[96];variant(log,p,"_dirty.r64");Rec r;regionstore::encodeRecord(r,k,raw.data());
  if(measuredExists(log)){
   auto f=measuredOpen(log,"r+");if(!f)return false;
   unsigned size=measuredSize(f,log);
   bool ok=size==e.end||platformFileTruncate(f,e.end,log);
   measuredClose(f,log);if(!ok)return false;
  }
  auto f=measuredOpen(log,"a");if(!f)return false;
  if(measuredSize(f,log)!=e.end){measuredClose(f,log);return false;}
  if(crash==1){measuredWrite(f,r.h,5,log);measuredFinish(f,log);e.valid=false;return false;}
  bool ok=writeRec(f,r,log);ok=measuredFinish(f,log)&&ok;
  if(!ok){e.valid=false;return false;}
  if(crash==2){e.valid=false;return false;} // durable, unacknowledged
  unsigned off=e.end;e.end+=10+r.n;e.insert(k,off+1);++edits;
  Raw verify;int s=read(p,k,verify);if(s!=1||verify!=raw){e.valid=false;return false;}
  if(maintenance&&interval&&edits%interval==0)checkpoint(p,e);
  return true;
 }
 bool compact(const char*p){
  ++io.compact;char tmp[96],bak[96],log[96];variant(tmp,p,"_temp.r64");variant(bak,p,"_bak.r64");variant(log,p,"_dirty.r64");
  Buffer tableBuf(HEAD);uint8_t*table=tableBuf.p;memset(table,0,HEAD);put(table,MAGIC);unsigned pos=HEAD;Rec r;Raw raw;
  // Materialize the latest values with the same codec, including explicit air.
  auto latest=[&](unsigned k,Rec&out)->int{
   Index&e=index(p);if(!e.valid)return -1;unsigned off=e.lookup(k);
   if(off){auto f=measuredOpen(log,"r");if(!f)return -1;
    bool ok=measuredSeek(f,off-1,0,log)&&readRec(f,out,log)==1&&out.h[2]==k;
    measuredClose(f,log);return ok?1:-1;}
   int s=snapshot(p,k,out,Direct);
   if(s==0&&!measuredExists(p))s=snapshot(bak,k,out,Direct);
   return s;
  };
  for(unsigned k=0;k<256;++k){int s=latest(k,r);if(s<0)return false;
   if(s){put(table+4+4*k,pos);pos+=10+r.n;}}
  auto f=measuredOpen(tmp,"w");if(!f)return false;
  bool ok=measuredWrite(f,table,HEAD,tmp)==HEAD;
  for(unsigned k=0;k<256&&ok;++k)if(get(table+4+4*k)){
   ok=latest(k,r)==1&&writeRec(f,r,tmp);
  }
  ok=measuredFinish(f,tmp)&&ok;if(!ok)return false;
  for(unsigned k=0;k<256;++k){int s=snapshot(tmp,k,r,Direct);
   if(s!=int(get(table+4+4*k)!=0)||(s==1&&!regionstore::decode(r,raw.data())))return false;}
  if(crash==4)return false;
  if(measuredExists(p)){
   if(measuredExists(bak)&&!measuredRemove(bak))return false;
   if(!measuredRename(p,bak))return false;
  }
  if(crash==5)return false;
  if(!measuredRename(tmp,p))return false;
  if(crash==6)return false;
  for(unsigned i=0;i<2;++i){char cp[96];variant(cp,p,i?"_ck1.r64":"_ck0.r64");
   if(measuredExists(cp)&&!measuredRemove(cp))return false;}
  if(measuredExists(log)&&!measuredRemove(log))return false;
  reset();return true;
 }
};
struct Adapter {
 Layout layout;Snapshot mode;int interval;unsigned entries;Store store;
 Adapter(Layout l,Snapshot s=Direct,int ck=0,unsigned e=2):layout(l),mode(s),interval(ck),entries(e),store(l,s,ck,e){
  if(l==R55){assert(regionstore::resizeCache(e));assert(regionstore::cacheBytes()<=1536);}
  else {
   free(regionstore::cache);regionstore::cache=nullptr;regionstore::cacheCapacity=0;
  }
  regionstore::invalidateCache();regionstore::cacheStats={};
 }
 void cold(){store.reset();regionstore::invalidateCache();}
 void path(char*p,int rx,int rz,unsigned bank,unsigned k){
  if(layout==R55)regionstore::path(p,96,3,rx*4,rz*4,int(bank*16+layer(k)));
  else path64(p,96,rx,rz,bank);
 }
 unsigned local(unsigned k){return layout==R55?k&63:k;}
 int read(int rx,int rz,unsigned bank,unsigned k,Raw&raw){
  char p[96];path(p,rx,rz,bank,k);
  return layout==R55?regionstore::scan(p,local(k),raw.data()):store.read(p,k,raw);
 }
 bool append(int rx,int rz,unsigned bank,unsigned k,const Raw&raw,bool maintenance=true){
  char p[96];path(p,rx,rz,bank,k);
  if(layout!=R55)return store.append(p,k,raw,maintenance);
  bool ok=regionstore::append(p,local(k),raw.data());Raw out;
  return ok&&read(rx,rz,bank,k,out)==1&&out==raw;
 }
 bool compact(int rx,int rz,unsigned bank){
  if(layout!=R55){char p[96];path(p,rx,rz,bank,0);return store.compact(p);}
  for(unsigned b=0;b<4;++b){char p[96];regionstore::path(p,96,3,rx*4,rz*4,int(bank*16+b*4));
   ++io.compact;if(!regionstore::compact(p))return false;}
  return true;
 }
 void counts(){
  if(layout==R55){io.scanned=regionstore::cacheStats.records;io.misses=regionstore::cacheStats.misses;}
 }
 size_t peakIndex(){
  if(layout==R55)return regionstore::cache?usable(regionstore::cache):0;
  return alloc.peak;
 }
};
