---
title: nosdk8266 free-heap indicator follows free()
summary: nosdk_free_heap_bytes() now adds the allocator free list (mallinfo fordblks) to the unused sbrk tail, so the heap indicator rises again after free(). Level 3 only (nosdk8266 compiles); not flashed.
---
`nosdk_free_heap_bytes()` only reported `_heap_end - brk`. picolibc's malloc never lowers the break, so memory returned by `free()` was invisible and the HUD/diag heap value froze after the first allocations. It now returns that tail plus `mallinfo().fordblks`.

## Validation
- nosdk8266 build (`nosdk8266/build-nosdk.sh`, MAIN_MHZ=160): compiles and links, IRAM 5212 B.
- Not run on hardware or in the emulator.
