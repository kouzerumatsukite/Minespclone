// Disposable NoSDK test only. Never use on personal saved flash.
#define R55W_REQUIRE(c) do{if(!(c)){platformSerialPrintf("[R55W] FAIL line=%d\n",__LINE__);return false;}}while(0)
static void handleVoxels(uint8_t raw[256],unsigned i){
 for(unsigned j=0;j<256;++j){
  // Terrain-like material runs of variable length, plus a few sparse edits.
  unsigned y=j/32,z=(j/4)&7,x=(j&3)*2,h=2+((i+z+x/4)%5);
  unsigned lo=y<h?2:y==h?4:0,hi=y<h?2:y==h&&((x+z+i)&3)?4:0;raw[j]=uint8_t(lo|(hi<<4));
 }
 if(i%9==0)memset(raw,0,256);
}
static bool handleExpect(const char* p,unsigned k,unsigned i){
 uint8_t got[256],want[256];handleVoxels(want,i);
 return regionstore::scan(p,k,got)==1&&!memcmp(got,want,256);
}
static bool r55WriteHandleProbe(){
 using namespace regionstore;
 R55W_REQUIRE(fs_ready);R55W_REQUIRE(resizeCache(2));platformMkdir("/t0");
 const char* cut="/t0/r_31_31_b0.r55",*dirty="/t0/r_31_31_b0_dirty.r55";
 uint8_t raw[256];
 if(!platformExists(dirty)){
  R55W_REQUIRE(configureWriteHandles(2));
  for(unsigned k=0;k<16;++k){handleVoxels(raw,k);R55W_REQUIRE(append(cut,k,raw));}
  invalidateCache();for(unsigned k=0;k<16;++k)R55W_REQUIRE(handleExpect(cut,k,k));
  platformSerialPrintf("[R55W] READY prior=16 file_impl=%u\n",(unsigned)sizeof(File::Impl));return true;
 }
 platformSerialPrintf("[R55W] COMMAND\n");
 int command=-1;
 while(command!='p'&&(command<'0'||command>'5')){while(!Serial.available())platformYield();command=Serial.read();}
 if(command!='p'){
   unsigned route=unsigned(command-'0')/3+1,mode=unsigned(command-'0')%3;
   {
   R55W_REQUIRE(configureWriteHandles(mode));invalidateCache();
   char p[2][64];for(unsigned j=0;j<route;++j)platformSnprintf(p[j],64,"/t0/r_%u_%u_b0.r55",30u,j);
   writeHandleStats={};nosdk_lfs_detail::writeProbe={};uint32_t before=platformFreeHeap(),lowest=before,begin=platformMicros();
   for(unsigned i=0;i<96;++i){
    handleVoxels(raw,i);R55W_REQUIRE(append(p[i%route],i%63,raw));
    uint32_t now=platformFreeHeap();if(now<lowest)lowest=now;R55W_REQUIRE(liveWriteHandles()<=mode);
   }
   uint32_t time=platformMicros()-begin,after=platformFreeHeap();closeWriteHandles();uint32_t closed=platformFreeHeap();
   auto w=nosdk_lfs_detail::writeProbe;auto s=writeHandleStats;
   R55W_REQUIRE(s.syncs==96&&s.opens+s.hits==96&&s.opens==s.closes);
   invalidateCache();unsigned bytes=0;for(unsigned j=0;j<route;++j){
    char d[64];variant(d,p[j],"_dirty.r55");PlatformFile f=platformOpen(d,"r");R55W_REQUIRE(f);bytes+=platformFileSize(f,d);platformFileClose(f,d);
    for(unsigned k=0;k<63;++k){int last=-1;for(unsigned i=0;i<96;++i)if(i%route==j&&i%63==k)last=int(i);
     if(last>=0)R55W_REQUIRE(handleExpect(p[j],k,unsigned(last)));else R55W_REQUIRE(scan(p[j],k,raw)==0);}
   }
   platformSerialPrintf("[R55W] route=%u mode=%u edits=96 us=%lu bytes=%u opens=%lu hits=%lu syncs=%lu closes=%lu programs=%lu program_bytes=%lu erases=%lu heap_before=%lu heap_low=%lu heap_after=%lu heap_closed=%lu entry=%u\n",
    route,mode,(unsigned long)time,bytes,(unsigned long)s.opens,(unsigned long)s.hits,(unsigned long)s.syncs,(unsigned long)s.closes,(unsigned long)w.programs,(unsigned long)w.bytes,(unsigned long)w.erases,(unsigned long)before,(unsigned long)lowest,(unsigned long)after,(unsigned long)closed,(unsigned)sizeof(WriteHandle));
  }
  platformSerialPrintf("[R55W] BENCH PASS\n");return true;
 }
 R55W_REQUIRE(configureWriteHandles(2));invalidateCache();
 for(unsigned k=0;k<16;++k)R55W_REQUIRE(handleExpect(cut,k,k));
 int a=scan(cut,16,raw),b=scan(cut,17,raw);
 R55W_REQUIRE((a==0||a==1)&&(b==0||b==1)&&!(a==0&&b==1));
 if(a==1)R55W_REQUIRE(handleExpect(cut,16,16));if(b==1)R55W_REQUIRE(handleExpect(cut,17,17));
 platformSerialPrintf("[R55W] RECOVERY a=%d b=%d\n",a,b);
 if(!a){handleVoxels(raw,16);R55W_REQUIRE(append(cut,16,raw));}
 platformSerialPrintf("[R55W] ACK1\n");
 if(!b){handleVoxels(raw,17);R55W_REQUIRE(append(cut,17,raw));}
 platformSerialPrintf("[R55W] ACK2\n");
 invalidateCache();for(unsigned k=0;k<18;++k)R55W_REQUIRE(handleExpect(cut,k,k));
 platformSerialPrintf("[R55W] PASS\n");return true;
}
#undef R55W_REQUIRE
