#pragma once

#include "t3/core.h"


typedef double time_base_t;
typedef uint64_t ticks_t;
typedef uint32_t frame_t;


extern ticks_t hal_get_ticks();
extern void hal_sleep(uint64_t ticks);