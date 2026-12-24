// Exercise placement and fallback with an ESP-IDF heap capability shim.
#include <cstdlib>
#include <cstddef>
#include <cassert>
static constexpr unsigned MALLOC_CAP_SPIRAM=1, MALLOC_CAP_8BIT=2, MALLOC_CAP_INTERNAL=4;
static bool external_available=true, external_fail=false;
static unsigned external_allocs=0;
static size_t heap_caps_get_free_size(unsigned) { return external_available?1000000:0; }
static size_t heap_caps_get_largest_free_block(unsigned) { return heap_caps_get_free_size(0); }
static void *heap_caps_malloc(size_t n,unsigned caps) {
  if(caps & MALLOC_CAP_SPIRAM) {
    if(!external_available || external_fail) return nullptr;
    ++external_allocs;
  }
  return std::malloc(n);
}
#define MINESPCLONE_TEST_HOOKS 1
#define MINESPCLONE_TEST_PSRAM 1
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
int main() {
  setDefaultConfig();
  WorldViewDistance request={512,17,80,true,true,true,WORLD_POOL_PREFER_PSRAM};
  assert(worldApplyViewDistance(request,true));
  assert(resetPoolAndGrid() && worldPoolUsesPsram() && external_allocs==1);
  releaseWorldMemoryAfterSave();
  external_fail=true;
  assert(resetPoolAndGrid() && !worldPoolUsesPsram());
  releaseWorldMemoryAfterSave();
  external_available=false;
  assert(resetPoolAndGrid() && !worldPoolUsesPsram());
  releaseWorldMemoryAfterSave();
}
