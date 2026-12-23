// Disposable ESPemu test only. No player saves or real flash.
#define R55S_REQUIRE(c) do{if(!(c)){platformSerialPrintf("[R55S] FAIL line=%d\n",__LINE__);return false;}}while(0)
static void segmentPattern(uint8_t raw[256],unsigned i){
 uint32_t v=i+1234567U;for(unsigned j=0;j<256;++j){v^=v<<13;v^=v>>17;v^=v<<5;raw[j]=uint8_t(v);}if(i%13==0)memset(raw,0,256);
}
static bool segmentCheck(const char* p,unsigned count,bool hasNew){
 uint8_t raw[256],expected[256];
 for(unsigned k=0;k<64;++k){
  int got=regionstore::scan(p,k,raw);
  if(k==63&&hasNew){segmentPattern(expected,999);R55S_REQUIRE(got==1&&!memcmp(raw,expected,256));continue;}
  int latest=-1;for(unsigned j=0;j<count;++j)if(j%63==k)latest=int(j);
  if(latest<0){R55S_REQUIRE(got==0);continue;}
  segmentPattern(expected,unsigned(latest));R55S_REQUIRE(got==1&&!memcmp(raw,expected,256));
 }
 return true;
}
static bool r55SegmentProbe(){
 R55S_REQUIRE(fs_ready);R55S_REQUIRE(regionstore::resizeCache(2));platformMkdir("/t0");
 const char* p="/t0/r_31_31_b0.r55",*d="/t0/r_31_31_b0_dirty.r55";
 uint8_t raw[256];regionstore::Record rec;
 // Count edits before the first actual boundary crossing using real record sizes.
 unsigned count=0,used=regionstore::segment::headerBytes;
 for(;;++count){segmentPattern(raw,count);regionstore::encodeRecord(rec,count,raw,platformYield);if(used+10U+rec.n>4096)break;used+=10U+rec.n;}
 R55S_REQUIRE(count>0&&count<63);
 if(!platformExists(d)){
  for(unsigned i=0;i<count;++i){segmentPattern(raw,i);R55S_REQUIRE(regionstore::append(p,i,raw));}
  regionstore::invalidateCache();R55S_REQUIRE(segmentCheck(p,count,false));
  // Benchmark legacy vs same segmented append/read path on real LittleFS.
  for(unsigned mode=0;mode<2;++mode){
   const char* q=mode?"/t0/r_30_30_b0.r55":"/w0/r_30_30.r55";platformMkdir("/w0");
   char overlay[64];regionstore::variant(overlay,q,"_dirty.r55");
   const unsigned edits=96;uint32_t t=platformMicros();
   for(unsigned i=0;i<edits;++i){segmentPattern(raw,i);R55S_REQUIRE(regionstore::append(q,i%63,raw));}
   uint32_t appendUs=platformMicros()-t;
   PlatformFile f=platformOpen(overlay,"r");R55S_REQUIRE(f);unsigned bytes=platformFileSize(f,overlay);platformFileClose(f,overlay);
   regionstore::invalidateCache();auto old=regionstore::cacheStats.records;t=platformMicros();
   auto e=regionstore::indexDirty(overlay);uint32_t cold=platformMicros()-t;
   R55S_REQUIRE(e&&e->valid&&e->clean&&e->segmented==(mode!=0));
   unsigned records=regionstore::cacheStats.records-old;
   R55S_REQUIRE(segmentCheck(q,edits,false));
   platformSerialPrintf("[R55S] mode=%u bytes=%u append_us=%lu cold_us=%lu records=%u cache=%u\n",mode,bytes,(unsigned long)appendUs,(unsigned long)cold,records,(unsigned)sizeof(regionstore::CacheEntry));
  }
  platformSerialPrintf("[R55S] READY prior=%u bytes=%u\n",count,used);return true;
 }
 // Every rerun begins by verifying ALL previously acknowledged keys, then
 // checks the new key: absent or exact, never a different / broken record.
 regionstore::invalidateCache();int got=regionstore::scan(p,63,raw);
 R55S_REQUIRE(got==0||got==1);R55S_REQUIRE(segmentCheck(p,count,got==1));
 if(!got){segmentPattern(raw,999);platformSerialPrintf("[R55S] APPEND boundary\n");R55S_REQUIRE(regionstore::append(p,63,raw));}
 regionstore::invalidateCache();R55S_REQUIRE(segmentCheck(p,count,true));
 platformSerialPrintf("[R55S] PASS recovered=%d\n",got);return true;
}
#undef R55S_REQUIRE
