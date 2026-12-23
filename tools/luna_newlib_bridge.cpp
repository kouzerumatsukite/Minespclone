// Experimental allocator/syscall bridge for the Arduino Xtensa newlib archive.
// The normal NoSDK build uses picolibc. This bridge is only for the host's
// available Windows cross linker, and its allocator costs are reported separately.
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>

extern "C" void* _sbrk(ptrdiff_t);
struct alignas(8) Block { size_t size; Block* next; bool free; };
static Block* first;
static size_t freeBytes, largestFree, allocatedBytes, arenaBytes;
static size_t lowHeap=SIZE_MAX,lowBlock=SIZE_MAX;
static uintptr_t lowStack=UINTPTR_MAX;
static uintptr_t initialStack;
static size_t peakCombined, peakArena, peakStack;
extern "C" char _heap_end,_stack_top;
extern "C" void luna_stack_sample() {
  uintptr_t sp;__asm__ volatile("mov %0, a1":"=a"(sp));
  if(sp<lowStack)lowStack=sp;
  size_t depth=initialStack>sp?initialStack-sp:0;
  if(depth>peakStack)peakStack=depth;
  if(arenaBytes>peakArena)peakArena=arenaBytes;
  if(arenaBytes+depth>peakCombined)peakCombined=arenaBytes+depth;
}
extern "C" void luna_stack_init() {
  uintptr_t sp;__asm__ volatile("mov %0, a1":"=a"(sp));
  initialStack=sp;
}
static void stats() {
  freeBytes=largestFree=allocatedBytes=0;
  for(Block* b=first;b;b=b->next) {
    if(b->free) {freeBytes+=b->size;if(b->size>largestFree)largestFree=b->size;}
    else allocatedBytes+=b->size;
  }
}
static void watermark() {
  stats();uintptr_t brk=(uintptr_t)_sbrk(0),end=(uintptr_t)&_heap_end;
  size_t tail=brk<end?end-brk:0,h=tail+freeBytes,b=tail>largestFree?tail:largestFree;
  if(h<lowHeap)lowHeap=h;if(b<lowBlock)lowBlock=b;
  luna_stack_sample();
}
extern "C" void luna_reset_watermark(){lowHeap=lowBlock=SIZE_MAX;lowStack=UINTPTR_MAX;watermark();}
extern "C" void luna_reset_combined(){peakCombined=peakArena=peakStack=0;luna_stack_sample();}
extern "C" size_t luna_peak_combined(){return peakCombined;}
extern "C" size_t luna_peak_arena(){return peakArena;}
extern "C" size_t luna_peak_stack(){return peakStack;}
extern "C" size_t luna_min_heap(){return lowHeap;}
extern "C" size_t luna_min_block(){return lowBlock;}
extern "C" size_t luna_stack_used(){return lowStack<initialStack?initialStack-lowStack:0;}
extern "C" void* malloc(size_t n) {
  if(!n)n=1;
  if(n>0x100000u)return nullptr;
  n=(n+7u)&~size_t(7);
  Block* last=nullptr;
  for(Block* b=first;b;b=b->next) {
    if(b->free&&b->size>=n) {
      if(b->size>=n+sizeof(Block)+8) {
        Block* t=(Block*)((uint8_t*)(b+1)+n);
        t->size=b->size-n-sizeof(Block);t->next=b->next;t->free=true;
        b->next=t;b->size=n;
      }
      b->free=false;watermark();return b+1;
    }
    last=b;
  }
  size_t bytes=(sizeof(Block)+n+7u)&~size_t(7);
  void* p=_sbrk(bytes);
  if(p==(void*)-1)return nullptr;
  Block* b=(Block*)p;b->size=bytes-sizeof(Block);b->next=nullptr;b->free=false;
  if(last)last->next=b;else first=b;
  arenaBytes+=bytes;watermark();return b+1;
}
extern "C" void free(void* p) {
  if(!p)return;
  Block* b=((Block*)p)-1;b->free=true;
  for(Block* a=first;a&&a->next;) {
    Block* t=a->next;
    if(a->free&&t->free&&(uint8_t*)(a+1)+a->size==(uint8_t*)t) {
      a->size+=sizeof(Block)+t->size;a->next=t->next;
    } else a=t;
  }
  watermark();
}
extern "C" void* realloc(void* p,size_t n) {
  if(!p)return malloc(n);
  if(!n){free(p);return nullptr;}
  Block* b=((Block*)p)-1;if(n<=b->size)return p;
  void* q=malloc(n);if(q){memcpy(q,p,b->size);free(p);}return q;
}
extern "C" void* calloc(size_t n,size_t s) {
  if(s&&n>SIZE_MAX/s)return nullptr;
  void* p=malloc(n*s);if(p)memset(p,0,n*s);return p;
}
extern "C" char _heap_end;
extern "C" size_t luna_largest_free() {
  stats();
  uintptr_t brk=(uintptr_t)_sbrk(0),end=(uintptr_t)&_heap_end;
  size_t tail=brk<end?end-brk:0;
  return tail>largestFree?tail:largestFree;
}
extern "C" size_t luna_usable(void* p) {return p?(((Block*)p)-1)->size:0;}
extern "C" struct mallinfo mallinfo() {
  stats();struct mallinfo m={};m.arena=arenaBytes;m.uordblks=allocatedBytes;
  m.fordblks=freeBytes;return m;
}
extern "C" void* sbrk(ptrdiff_t n){return _sbrk(n);}
struct _reent;
extern "C" void* _malloc_r(_reent*,size_t n){return malloc(n);}
extern "C" void _free_r(_reent*,void* p){free(p);}
extern "C" void* _realloc_r(_reent*,void* p,size_t n){return realloc(p,n);}
extern "C" void* _sbrk_r(_reent*,ptrdiff_t n){return _sbrk(n);}
extern "C" int _write(int,const void*,size_t);
extern "C" int _write_r(_reent*,int f,const void* p,size_t n){return _write(f,p,n);}
extern "C" int _read_r(_reent*,int,void*,size_t){return 0;}
extern "C" int _close_r(_reent*,int){return -1;}
extern "C" int _fstat_r(_reent*,int,void*){return -1;}
extern "C" int _lseek_r(_reent*,int,int,int){return -1;}
void* operator new(size_t n){return malloc(n);}
void* operator new[](size_t n){return malloc(n);}
void operator delete(void* p) noexcept {free(p);}
void operator delete[](void* p) noexcept {free(p);}
void operator delete(void* p,size_t) noexcept {free(p);}
void operator delete[](void* p,size_t) noexcept {free(p);}
