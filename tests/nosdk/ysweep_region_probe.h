// Disposable ESPemu NoSDK benchmark only.
#include "../shared/ysweep_region_fixture.h"
#define YREG_REQUIRE(c) do{if(!(c)){platformSerialPrintf("[YREG] FAIL line=%d\n",__LINE__);return false;}}while(0)
static bool ysweepRegionProbe(){
  for(unsigned height:{32u,128u})for(bool sparse:{false,true}){
    YREG_REQUIRE(ysweepRegionFixture(height,-32,sparse));
    deviceSelectRenderer(1);unknown_fog=sparse;cfg.fog_enabled=false;
    // Verify actual TFT output before timing; hash instrumentation is
    // disabled during the benchmark to avoid per-pixel overhead.
    uint32_t reference=0;
    for(bool enabled:{false,true}){
      ysweep_region_enabled=enabled;probeYHashEnabled=true;probeYHash=2166136261U;
      engineRenderViewport();probeYHashEnabled=false;
      if(!enabled)reference=probeYHash;
      else YREG_REQUIRE(reference==probeYHash);
    }
    platformSerialPrintf("[YREG] parity h=%u sparse=%u hash=%lu\n",height,sparse,(unsigned long)reference);
    for(unsigned rep=0;rep<7;++rep)for(unsigned phase=0;phase<2;++phase){
      bool enabled=((rep+phase)&1)!=0;ysweep_region_enabled=enabled;
      const uint32_t heap=platformFreeHeap();
      uint32_t start=platformMicros();engineRenderViewport();uint32_t us=platformMicros()-start;
      platformSerialPrintf("[YREG] h=%u sparse=%u enabled=%u rep=%u us=%lu jumps=%lu cells=%lu proofs=%lu touches=%lu table=%lu heap_delta=%lu heap=%lu after=%lu\n",
        height,sparse,enabled,rep,(unsigned long)us,(unsigned long)ysweep_region_stats.jumps,(unsigned long)ysweep_region_stats.cells,
        (unsigned long)ysweep_region_stats.proofs,(unsigned long)ysweep_region_stats.touches,
        (unsigned long)ysweep_region_stats.tableBytes,(unsigned long)ysweep_region_stats.heapBytes,(unsigned long)heap,(unsigned long)platformFreeHeap());
    }
    releaseWorldMemoryAfterSave();
  }
  platformSerialPrintf("[YREG] PASS\n");return true;
}
#undef YREG_REQUIRE
