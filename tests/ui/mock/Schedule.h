#pragma once
#include <functional>
#include <stdint.h>
static inline bool schedule_function(std::function<void()> f) { if (f) f(); return true; }
static inline bool schedule_recurrent_function_us(const std::function<bool()>&, uint32_t, const std::function<bool()>& = nullptr) { return true; }
static inline void run_scheduled_functions() {}
static inline void run_scheduled_recurrent_functions() {}
