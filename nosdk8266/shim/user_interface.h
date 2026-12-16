#pragma once
#include <stdint.h>
struct rst_info {
  uint32_t reason, exccause, epc1, epc2, epc3, excvaddr, depc;
};
static inline uint32_t system_get_free_heap_size() { return 0; }
