// Test-only #159 probe; compiled into disposable emulator fixture, never shipped.
extern "C" { volatile uint32_t tcut_phase=0, tcut_ack=0; }
static int tcutBoundary=0;
static void tcutRecordAck(int cx,int sy,int cz){
 if(tcut_phase!=1)return;
 const int gx=cx+(stream_offset_x>>3),gz=cz+(stream_offset_z>>3);
 if(gz==4 && gx==4 && sy==(tcutBoundary-1)/8)tcut_ack|=1;
 if(gz==4 && gx==5 && sy==tcutBoundary/8)tcut_ack|=2;
}
#define TC_REQUIRE(x) do { if(!(x)){platformSerialPrintf("[TCUT] FAIL line=%d\n",__LINE__);return false;} } while(0)
static int tcutX(int x){return x-stream_offset_x;}
static int tcutZ(int z){return z-stream_offset_z;}
static bool tcutPut(int x,int y,int z,uint8_t id){return worldSetVoxel(tcutX(x),y,tcutZ(z),id);}
static bool tcutClear(int x,int sy,int z){
 TC_REQUIRE(loadSingleSubChunk(tcutX(x)>>3,sy,tcutZ(z)>>3));
 for(int y=sy*8;y<sy*8+8;++y)for(int zz=z;zz<z+8;++zz)for(int xx=x;xx<x+8;++xx)
   if(worldGetVoxel(tcutX(xx),y,tcutZ(zz)))TC_REQUIRE(tcutPut(xx,y,zz,BLOCK_AIR));
 return true;
}
static bool tcutMarker(int h){
 for(int y:{31,32,63,64,95,96,127})if(y<h){
   TC_REQUIRE(loadSingleSubChunk(tcutX(28)>>3,y>>3,tcutZ(36)>>3));
   TC_REQUIRE(worldGetVoxel(tcutX(28),y,tcutZ(36))==BLOCK_PLANKS);
 }return true;
}
static int tcutReadRecord(int x,int sy,bool upper){
 uint8_t raw[256];int cx=tcutX(x)>>3,cz=tcutZ(32)>>3;
 if(readStoredSubchunk(cx,sy,cz,raw)!=1)return -1;
 RawSubChunk old={}, newer={};
 if(upper)subchunkSetVoxelRaw(&old,0,0,4,BLOCK_GLASS);
 else {subchunkSetVoxelRaw(&old,4,7,4,BLOCK_PLANKS);newer=old;subchunkSetVoxelRaw(&newer,5,7,4,BLOCK_GLASS);}
 if(!memcmp(raw,old.voxels,256))return 0;
 if(!memcmp(raw,newer.voxels,256))return 1;
 return -2;
}
static bool tcutRun(char mode,int h){
 setDefaultConfig();cfg.world_h=h;cfg.world_slot=h==64?3:4;cfg.cols_xz=9;cfg.max_pool_slots=0;worldSeed=0x159A11;generatorVersion=CURRENT_GENERATOR;
 tcutBoundary=h/2; // 31/32 or 63/64
 if(mode=='s'){
   char dir[16];regionstore::worldDir(dir,sizeof(dir),cfg.world_slot);TC_REQUIRE(!platformExists(dir));TC_REQUIRE(initNewWorld());
   TC_REQUIRE(tcutClear(32,(tcutBoundary-1)/8,32));TC_REQUIRE(tcutClear(40,tcutBoundary/8,32));
   TC_REQUIRE(tcutPut(36,tcutBoundary-1,36,BLOCK_PLANKS));TC_REQUIRE(tcutPut(40,tcutBoundary,36,BLOCK_GLASS));
   for(int y:{31,32,63,64,95,96,127})if(y<h){TC_REQUIRE(loadSingleSubChunk(tcutX(28)>>3,y>>3,tcutZ(36)>>3));TC_REQUIRE(tcutPut(28,y,36,BLOCK_PLANKS));}
   player.x=tcutX(36)+.5f;player.z=tcutZ(36)+.5f;player.y=tcutBoundary-2;player.freefly=true;
   TC_REQUIRE(saveFullWorldStateToFlash(true));platformSerialPrintf("[TCUT] SEED PASS h=%d\n",h);return true;
 }
 SavedWorldMeta meta={};TC_REQUIRE(readSavedWorldMeta(meta)&&meta.world_h==h&&meta.seed==worldSeed);
 int pose = meta.py==tcutBoundary-2?0:meta.py==tcutBoundary+2?1:-1;
 TC_REQUIRE(pose>=0);TC_REQUIRE(continueSavedWorld());TC_REQUIRE(tcutMarker(h));
 int low=tcutReadRecord(32,(tcutBoundary-1)/8,false), high=tcutReadRecord(40,tcutBoundary/8,true);
 TC_REQUIRE(low>=0&&high>=0);
 TC_REQUIRE(loadSingleSubChunk(tcutX(32)>>3,(tcutBoundary-1)/8,tcutZ(32)>>3));
 TC_REQUIRE(loadSingleSubChunk(tcutX(40)>>3,tcutBoundary/8,tcutZ(32)>>3));
 TC_REQUIRE(worldGetVoxel(tcutX(36),tcutBoundary-1,tcutZ(36))==BLOCK_PLANKS);
 TC_REQUIRE(worldGetVoxel(tcutX(37),tcutBoundary-1,tcutZ(36))==(low?BLOCK_GLASS:BLOCK_AIR));
 TC_REQUIRE(worldGetVoxel(tcutX(40),tcutBoundary,tcutZ(36))==(high?BLOCK_AIR:BLOCK_GLASS));
 if(mode=='v'){platformSerialPrintf("[TCUT] VERIFY PASS h=%d low=%d high=%d pose=%d\n",h,low,high,pose);return true;}
 TC_REQUIRE(low==0&&high==0&&pose==0);
 TC_REQUIRE(tcutPut(37,tcutBoundary-1,36,BLOCK_GLASS));TC_REQUIRE(tcutPut(40,tcutBoundary,36,BLOCK_AIR));
 player.y=tcutBoundary+2;tcut_phase=1;
 TC_REQUIRE(saveFullWorldStateToFlash(true));tcut_phase=4;TC_REQUIRE(tcut_ack==3);
 platformSerialPrintf("[TCUT] MUTATE PASS h=%d ack=%u\n",h,(unsigned)tcut_ack);return true;
}
static void tcutEntry(){
 if(!fs_ready){platformSerialPrintf("[TCUT] FAIL mount\n");return;}
 platformSerialPrintf("[TCUT] READY\n");Serial.flush();
 while(!Serial.available())delay(1);char mode=Serial.read();
 while(!Serial.available())delay(1);char height=Serial.read();
 if((mode!='s'&&mode!='m'&&mode!='v')||(height!='6'&&height!='8')){platformSerialPrintf("[TCUT] FAIL mode\n");return;}
 tcutRun(mode,height=='6'?64:128);Serial.flush();
}
