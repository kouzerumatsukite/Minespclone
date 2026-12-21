#pragma once
template <typename F> static inline bool schedule_function(F) { return false; }
static inline void run_scheduled_functions() {}
static inline void run_scheduled_recurrent_functions() {}
