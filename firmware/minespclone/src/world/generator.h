#pragma once
// V60c: terrain generation, included in the single engine translation unit.
// Requires cfg, worldSeed, generatorVersion and abs(int) from the engine/adapter.
// No world storage or renderer dependencies; voxel access is supplied by callbacks.
#include "../core/types.h"
#include "../core/noise.h"

static bool validPresetVersion(unsigned p,unsigned v){return v<=CURRENT_GENERATOR&&(p<5||(v>=3&&p<7)||(v>=4&&p<8)||(v>=5&&p<9));}
// V9: the menu/save controls remain in the familiar 32-block reference units.
// Older generators intentionally retain their exact terrain and blank upper banks.
static inline int generatorScale(){return generatorVersion>=9&&cfg.world_h>=64?cfg.world_h/32:1;}
static inline int generatorWaterLevel(){return cfg.water_level*generatorScale();}
static inline int generatorWorldHeight(){return generatorVersion>=9?cfg.world_h:32;}
static inline int generatorTreeLimit(){return 25*generatorScale();}
static inline int generatorCactusLimit(){return 28*generatorScale();}
static inline uint8_t newWorldGeneratorVersion(){return CURRENT_GENERATOR;}
static uint32_t fieldSeed(uint32_t tag){
  if(!generatorVersion)return tag; // exact V59/V59b legacy terrain
  uint32_t group=tag>=1200&&tag<1300?0x3000u:tag>=2000&&tag<3000?0x4000u:tag>=3000?0x2000u:0x1000u;
  return deriveSeed(deriveSeed(worldSeed,group),tag);
}

// River field: warped, signed value noise. Near-zero contours form channels.
// Returns distance in noise units, not geometric blocks.
static int riverDistance(int x,int z){
  int wx=x+noise2(x,z,64,fieldSeed(1201))/4;
  int wz=z+noise2(x,z,64,fieldSeed(1202))/4;
  return abs(noise2(wx,wz,96,fieldSeed(1203)));
}
static int temperature(int x,int z){return noise2(x,z,512,fieldSeed(3001));}
static int moisture(int x,int z){return noise2(x,z,384,fieldSeed(3002));}
static int ruggedness(int x,int z){return noise2(x,z,256,fieldSeed(3003));}
static int continentalness(int x,int z){return noise2(x,z,1024,fieldSeed(3004));}
// V59i: warped climate boundary, with continuous aridity and independent detail.
static int coastInfluence(int x,int z){
  int c=continentalness(x,z);
  int t=(80-c)*256/104;
  return noiseFade(t<0?0:t>256?256:t);
}
static int desertSuitability(int x,int z){
  int wx=x+noise2(x,z,192,fieldSeed(3010))/2;
  int wz=z+noise2(x,z,192,fieldSeed(3011))/2;
  int t=temperature(wx,wz),m=moisture(wx,wz);
  int hot=t-30,dry=-m-16;
  int v=(hot<dry?hot:dry)+noise2(x,z,48,fieldSeed(3012))/4+noise2(x,z,12,fieldSeed(3013))/8;
  return v-coastInfluence(x,z)/12;
}
static int climateAt(int x,int z,int h){
  if(cfg.world_preset==5)return 1;
  if(cfg.world_preset==6)return 2;
  if(cfg.world_preset==8){h/=generatorScale();int t=temperature(x,z)-(h>12?(h-12)*5:0),m=moisture(x,z);
    if(t<-42)return 2;
    if(generatorVersion>=7){if(desertSuitability(x,z)>0 && h<=23)return 1;}
    else if(t>30&&m<-16)return 1;
  }
  return 0;
}
// V59h: regional availability in [0,256], independent of river contour.
static int riverAvailability(int x,int z){
  int n=noise2(x,z,512,fieldSeed(1205));
  int m=moisture(x,z);
  int v=(n*3+m)/4;
  // Coastal bias only in Mixed worlds, not the standalone Riverlands preset.
  if(generatorVersion>=7&&cfg.world_preset==8)v+=coastInfluence(x,z)*32/256;
  int t=(v+35)*256/95;
  return noiseFade(t<0?0:t>256?256:t);
}
static int carveRegionalRiver(int x,int z,int h,int sea){
  int a=riverAvailability(x,z);if(!a)return h;
  int d=riverDistance(x,z),core=(7*a+128)/256,outer=(24*a+128)/256;
  if(d>=outer)return h;
  int bed=sea-2*generatorScale()-noise2(x,z,32,fieldSeed(1204))*generatorScale()/96;
  if(bed<1)bed=1;
  int target=noiseLerp(h,bed,a);
  if(target>=h)return h;
  return d<=core?target:noiseLerp(target,h,noiseFade((d-core)*256/(outer-core)));
}
// Suitability controls coastal surface material, not elevation.
static int beachSuitability(int x,int z){return noise2(x,z,128,fieldSeed(3005));}
static int terrainHeight(int x,int z){
  const int scale=generatorScale(),ground=cfg.base_ground*scale,sea=generatorWaterLevel();
  const int ceiling=generatorWorldHeight()-3;
  if(cfg.world_preset==3)return ground;
  int broad=noise2(x,z,96,fieldSeed(101)),detail=noise2(x,z,16,fieldSeed(303)),small=noise2(x,z,8,fieldSeed(404));
  int h=ground;
  if(cfg.world_preset==8){
    int c=continentalness(x,z),r=ruggedness(x,z);
    int plains=ground+(broad*3+detail*2+small)*scale/128;
    int hills=ground+2*scale+(broad*5+noise2(x,z,32,fieldSeed(202))*5+detail*3+small)*scale/128;
    int mask=noise2(x,z,128,fieldSeed(505))+128;
    int ridge=128-abs(noise2(x+noise2(x,z,64,fieldSeed(606))/8,z,32,fieldSeed(707)));
    int mountains=ground+4*scale+(broad*4+detail*3+small*2)*scale/128+mask*ridge*20*scale/32768;
    int land=r<0?noiseLerp(plains,hills,noiseFade((r+128)*2)):noiseLerp(hills,mountains,noiseFade(r*2));
    int floor=sea-4*scale+(c*4+broad*2+detail)*scale/128;
    if(c<=-24)h=floor;
    else if(c<24)h=noiseLerp(floor,land,noiseFade((c+24)*256/48));else h=land;
    // Same river field, common sea level, static channels. Transition off shore naturally.
    if(c>-24&&generatorVersion>=6)h=carveRegionalRiver(x,z,h,sea);
    else if(c>-24){int d=riverDistance(x,z),bed=sea-2-noise2(x,z,32,fieldSeed(1204))/96;
      if(d<=7){if(h>bed)h=bed;}else if(d<24){int bank=noiseLerp(bed,h,noiseFade((d-7)*256/17));if(bank<h)h=bank;}
    }
    return h<1?1:h>ceiling?ceiling:h;
  }
  if(cfg.world_preset==7){int c=continentalness(x,z);h=ground+(c*9+broad*3+detail*2)*scale/128;return h<1?1:h>23*scale?23*scale:h;}
  if(cfg.world_preset==5)h+=(broad*3+noise2(x,z,24,fieldSeed(1301))*4+small)*scale/128;
  else if(cfg.world_preset==6)h+=(broad*5+noise2(x,z,32,fieldSeed(202))*5+detail*3+small)*scale/128;
  else if(cfg.world_preset==0)h+= (broad*3+detail*2+small)*scale/128;
  else if(cfg.world_preset==1||cfg.world_preset==4)h+=(broad*5+noise2(x,z,32,fieldSeed(202))*5+detail*3+small)*scale/128;
  else {
    int mask=noise2(x,z,128,fieldSeed(505))+128;
    int ridge=128-abs(noise2(x+noise2(x,z,64,fieldSeed(606))/8,z,32,fieldSeed(707)));
    h+=(broad*4+detail*3+small*2)*scale/128 + mask*ridge*20*scale/32768;
  }
  if(cfg.world_preset==4&&generatorVersion>=6){h=carveRegionalRiver(x,z,h,sea);return h<1?1:h>ceiling?ceiling:h;}
  if(cfg.world_preset==4){
    int d=riverDistance(x,z), water=cfg.water_level;
    int bed=water-2-noise2(x,z,32,fieldSeed(1204))/96;
    if(bed<1)bed=1;
    if(d<=7)h=h<bed?h:bed;
    else if(d<24){
      int t=noiseFade((d-7)*256/17);
      int bank=noiseLerp(bed,h,t);
      if(bank<h)h=bank;
    }
    return h<1?1:h>ceiling?ceiling:h;
  }
  return h<3?3:h>ceiling?ceiling:h;
}
// Evaluate only near water level; slope and actual neighboring wet terrain
// distinguish beaches from inland lowlands. Cold shores retain snow/ice.
static int shoreType(int x,int z,int h,int climate){
  if(climate==2)return 0;
  if(climate==1){
    // Narrow moist corridors along actual potential river channels.
    if(generatorVersion>=7&&cfg.world_preset==8&&h>=generatorWaterLevel()&&h<=generatorWaterLevel()+2&&riverAvailability(x,z)>96&&riverDistance(x,z)<10)return 0;
    return 1;
  }
  if(cfg.world_preset==3)return 0;
  int sea=generatorWaterLevel();
  if(h<sea)return 1; // sandy submerged sediment
  if(h>sea+2)return 0;
  int suit=beachSuitability(x,z);
  if(suit<-35)return 0;
  int a=terrainHeight(x-1,z),b=terrainHeight(x+1,z),c=terrainHeight(x,z-1),d=terrainHeight(x,z+1);
  if(abs(a-h)>3||abs(b-h)>3||abs(c-h)>3||abs(d-h)>3)return 2;
  int reach=2+(suit+128)*6/255;
  if(a<sea||b<sea||c<sea||d<sea)return 1;
  for(int r=2;r<=reach;r+=2){
    if(terrainHeight(x-r,z)<sea||terrainHeight(x+r,z)<sea||terrainHeight(x,z-r)<sea||terrainHeight(x,z+r)<sea)return 1;
  }
  return 0;
}
static bool terrainCave(int x,int y,int z,int height){
  if(cfg.world_preset==0||cfg.world_preset==3||y<2||y>height-2)return false;
  int a=noise3(x,y,z,12,fieldSeed(801)),b=noise3(x,y,z,8,fieldSeed(902));
  // Intersect two near-zero density bands to form winding tunnels.
  int width=cfg.world_preset==2||(cfg.world_preset==8&&ruggedness(x,z)>32)?35:25;
  return abs(a)<width && abs(b)<width && noise2(x,z,48,fieldSeed(1003))>-55;
}
static const char* terrainName(unsigned p){switch(p){case 0:return "Plains";case 1:return "Hills";case 2:return "Mountains";case 3:return "Superflat";case 4:return "Riverlands";case 5:return "Desert";case 6:return "Snowlands";case 7:return "Ocean";case 8:return "Mixed";default:return "Unknown";}}
static int treeDensity(int x,int z){return noise2(x,z,64,fieldSeed(2002));}
static bool treeAllowed(int x,int z,int h){return (climateAt(x,z,h)==0||(generatorVersion>=7&&cfg.world_preset==8&&climateAt(x,z,h)==1&&shoreType(x,z,h,1)==0))&&h>generatorWaterLevel()+1&&h<generatorTreeLimit()&&(generatorVersion<6||shoreType(x,z,h,0)==0);}
template<class Put,class Get>
static bool generateTrees(int bx,int bz,int lo,int hi,int world_h,Put put,Get get){
  // Each 8x8 candidate cell has one jittered origin. Neighbor origins are evaluated independently.
  const int radius=4;
  const int firstCx=noiseCell(bx-radius,8);
  for(int cz=noiseCell(bz-radius,8);cz<=noiseCell(bz+7+radius,8);++cz)
  for(int cx=firstCx;cx<=noiseCell(bx+7+radius,8);++cx){
    if(cx==firstCx)platformYield(); // Keep tree-candidate rows cooperative too.
    uint32_t pos=hash2d(cx,cz,fieldSeed(2003));
    int wx=cx*8+int(pos&7),wz=cz*8+int((pos>>3)&7);
    if(wx<bx-radius||wx>bx+7+radius||wz<bz-radius||wz>bz+7+radius)continue;
    int density=treeDensity(wx,wz),chance=24+(density+128)*104/255;
    if(int(hash2d(cx,cz,fieldSeed(2004))&255)>=chance)continue;
    int h=terrainHeight(wx,wz);if(!treeAllowed(wx,wz,h))continue;
    uint32_t shape=hash2d(wx,wz,fieldSeed(2005));
    int trunk=3+int(shape%5),r=1+int((shape>>4)%3);
    if(h+trunk+2>=world_h)trunk=world_h-h-3;
    if(trunk<3||hi<h+1||lo>h+trunk+2)continue;
    auto voxel=[&](int x,int y,int z,uint8_t id){
      x-=bx;z-=bz;if(x<0||x>7||z<0||z>7||y<lo||y>hi)return true;
      uint8_t old=get(x,y,z);if(old!=BLOCK_AIR&&!(id==BLOCK_WOOD&&old==BLOCK_LEAVES))return true;
      return put(x,y,z,id);
    };
    for(int y=h+1;y<=h+trunk;++y)if(!voxel(wx,y,wz,BLOCK_WOOD))return false;
    // Branches are short cardinal arms, with a raised tip; maximum horizontal reach 2.
    if(trunk>=5){int branches=1+int((shape>>8)&1);for(int k=0;k<branches;++k){
      int dir=int((shape>>(10+2*k))&3),dx=dir==0?1:dir==1?-1:0,dz=dir==2?1:dir==3?-1:0;
      int by=h+trunk-2-k;
      for(int n=1;n<=2;++n)if(!voxel(wx+dx*n,by,wz+dz*n,BLOCK_WOOD))return false;
      if(!voxel(wx+2*dx,by+1,wz+2*dz,BLOCK_WOOD))return false;
      for(int zz=-1;zz<=1;++zz)for(int xx=-1;xx<=1;++xx)if(!voxel(wx+2*dx+xx,by+2,wz+2*dz+zz,BLOCK_LEAVES))return false;
    }}
    for(int dy=-2;dy<=2;++dy){int rr=(abs(dy)==2)?r-1:r;for(int z=-rr;z<=rr;++z)for(int x=-rr;x<=rr;++x){
      if(abs(x)+abs(z)>rr+1)continue;
      if(!voxel(wx+x,h+trunk+dy,wz+z,BLOCK_LEAVES))return false;
    }}
  }
  return true;
}
static bool cactusAllowed(int x,int z,int h){
  if(cfg.world_preset!=5&&cfg.world_preset!=8)return false;
  if(h<=generatorWaterLevel()||h>=generatorCactusLimit())return false;
  if(climateAt(x,z,h)!=1||shoreType(x,z,h,1)!=1)return false;
  return terrainHeight(x-1,z)<=h&&terrainHeight(x+1,z)<=h&&terrainHeight(x,z-1)<=h&&terrainHeight(x,z+1)<=h;
}
static int cactusHeightAt(int x,int z,int h,int world_h){
  const uint32_t shape=hash2d(x,z,fieldSeed(2012));
  const uint32_t r=shape&7U;
  int ch=r==0?1:(r<=4?2:3);
  if(h+ch>=world_h)ch=world_h-1-h;
  return ch;
}
template<class Put,class Get>
static bool generateCacti(int bx,int bz,int lo,int hi,int world_h,Put put,Get get){
  // V64aj (generator 8): desert cacti, at most one per 4x4 cell with 0..2 jitter so two cacti
  // never spawn cardinally adjacent; completely local to the 8x8 subchunk.
  if(cfg.world_preset!=5&&cfg.world_preset!=8)return true;
  for(int cz=noiseCell(bz,4);cz<=noiseCell(bz+7,4);++cz)
  for(int cx=noiseCell(bx,4);cx<=noiseCell(bx+7,4);++cx){
    const uint32_t pos=hash2d(cx,cz,fieldSeed(2010));
    const int wx=cx*4+int(pos%3U),wz=cz*4+int((pos>>4)%3U);
    if(wx<bx||wx>bx+7||wz<bz||wz>bz+7)continue;
    const int density=noise2(wx,wz,48,fieldSeed(2011));
    const int chance=18+(density+128)*28/255;
    if(int(hash2d(cx,cz,fieldSeed(2013))&255)>=chance)continue;
    const int h=terrainHeight(wx,wz);
    if(!cactusAllowed(wx,wz,h))continue;
    const int ch=cactusHeightAt(wx,wz,h,world_h);
    if(ch<1||hi<h+1||lo>h+ch)continue;
    const int lx=wx-bx,lz=wz-bz;
    for(int y=h+1;y<=h+ch;++y){
      if(y<lo||y>hi)continue;
      if(get(lx,y,lz)!=BLOCK_AIR)break;
      if(!put(lx,y,lz,BLOCK_CACTUS))return false;
    }
  }
  return true;
}
// V10: sparse, deterministic lava chambers. Each 16x16 cell owns at most
// one small pool wholly inside its own cell. It may straddle 8x8 subchunks;
// its geometry and solid cover are derived from world coordinates only.
struct LavaChamber { int x,z,y,r; };
static LavaChamber terrainLavaChamber(int bx,int bz,int lo,int hi){
  LavaChamber pool={0,0,0,0};
  if(generatorVersion<10||cfg.world_preset==3||lo>8||hi<1)return pool;
  const int cx=noiseCell(bx,16),cz=noiseCell(bz,16);
  const uint32_t shape=hash2d(cx,cz,fieldSeed(1801));
  if(shape&7U)return pool; // one candidate per eight cells, on average
  pool.x=cx*16+4+int((shape>>3)&7U);
  pool.z=cz*16+4+int((shape>>6)&7U);
  pool.y=2+int((shape>>9)&3U); // bottom lava at Y=2..5
  pool.r=2+int((shape>>11)&1U);
  const int outer=pool.r+1;
  if(lo>pool.y+3||hi<pool.y-1||pool.x+outer<bx||pool.x-outer>bx+7||
     pool.z+outer<bz||pool.z-outer>bz+7){pool.r=0;return pool;}
  // Every shell voxel is at least two layers below the local surface;
  // a shallow valley or ocean floor rejects the complete candidate.
  for(int dz=-outer;dz<=outer;++dz)for(int dx=-outer;dx<=outer;++dx){
    if(dx*dx+dz*dz>outer*outer)continue;
    if(terrainHeight(pool.x+dx,pool.z+dz)<pool.y+5){pool.r=0;return pool;}
  }
  return pool;
}
// -1 means untouched legacy material; the explicitly closed stone shell
// prevents any generated cave from opening into a pool or breaching its roof.
static int terrainLavaMaterial(const LavaChamber &pool,int x,int y,int z){
  if(!pool.r||y<pool.y-1||y>pool.y+3)return -1;
  const int dx=x-pool.x,dz=z-pool.z,d2=dx*dx+dz*dz;
  const int outer=pool.r+1;
  if(d2>outer*outer)return -1;
  if(y==pool.y-1||y==pool.y+3||d2>pool.r*pool.r)return BLOCK_STONE;
  return y==pool.y?BLOCK_LAVA:BLOCK_AIR;
}
template<class Put,class Get>
static bool generateSubchunk(int base_wx,int base_wz,int sy,int world_h,Put put,Get get){
  if(generatorVersion<9)world_h=32; // preserve legacy empty upper banks and tree/cactus clipping
  if(sy<0||sy*8>=world_h)return true;
  int lo=sy*8,hi=lo+7;if(hi>=world_h)hi=world_h-1;
  const int sea=generatorWaterLevel(),rockLine=25*generatorScale();
  const LavaChamber lava=terrainLavaChamber(base_wx,base_wz,lo,hi);
  for(int z=0;z<8;++z){
    for(int x=0;x<8;++x){
    int wx=base_wx+x,wz=base_wz+z,h=terrainHeight(wx,wz),climate=climateAt(wx,wz,h);
    int shore=generatorVersion>=6?shoreType(wx,wz,h,climate):0;
    for(int y=lo;y<=hi;++y){
      uint8_t b=BLOCK_AIR;
      const int chamber=terrainLavaMaterial(lava,wx,y,wz);
      if(y==0)b=BLOCK_BEDROCK;
      else if(chamber>=0)b=(uint8_t)chamber;
      else if(y<=h&&!terrainCave(wx,y,wz,h)){
        bool sand=climate==1||(cfg.world_preset!=3&&h<=sea+1);
        bool rock=(cfg.world_preset==2||cfg.world_preset==8)&&h>=rockLine&&climate!=2;
        if(generatorVersion>=6){sand=shore==1;rock=rock||shore==2;}
        b=y<h-2||rock?BLOCK_STONE:y==h?(climate==2?BLOCK_SNOW:sand?BLOCK_SAND:BLOCK_GRASS):(sand?BLOCK_SAND:BLOCK_DIRT);
      }else if(y>h&&y<=sea&&cfg.world_preset!=3)b=(climate==2&&y==sea)?BLOCK_ICE:BLOCK_WATER;
      if(b&&!put(x,y,z,b))return false;
    }
    }
    platformYield(); // Cooperative boundary after each 8-column terrain row.
  }
  if(cfg.world_preset!=3&&generatorVersion>=2){
    if(!generateTrees(base_wx,base_wz,lo,hi,world_h,put,get))return false;
    if(generatorVersion>=8&&!generateCacti(base_wx,base_wz,lo,hi,world_h,put,get))return false;
    return true;
  }
  if(cfg.world_preset!=3){
    int wx=base_wx+3,wz=base_wz+3,h=terrainHeight(wx,wz);
    if(h>generatorWaterLevel()+1&&h<generatorTreeLimit()&&(hash2d(noiseCell(wx,8),noiseCell(wz,8),generatorVersion?fieldSeed(2001):99)&7U)==0){
      for(int y=h+1;y<=h+4;++y)if(y>=lo&&y<=hi&&!put(3,y,3,BLOCK_WOOD))return false;
      for(int y=h+3;y<=h+6;++y)if(y>=lo&&y<=hi){int r=y==h+6?1:2;
        for(int z=3-r;z<=3+r;++z)for(int x=3-r;x<=3+r;++x)if(get(x,y,z)==BLOCK_AIR&&!put(x,y,z,BLOCK_LEAVES))return false;
      }
    }
  }
  return true;
}

static void applyWorldPreset(uint8_t preset_id) {
  cfg.world_preset=preset_id%PRESET_COUNT;if(!validWorldHeight(cfg.world_h))cfg.world_h=32;
  const uint8_t ground[]={8,12,15,5,13,9,12,5,11},water[]={5,7,7,0,7,0,7,12,8};
  cfg.base_ground=ground[cfg.world_preset];cfg.water_level=water[cfg.world_preset];
  if(cfg.cols_xz<4||cfg.cols_xz>MAX_COLS_XZ)cfg.cols_xz=5;
}

