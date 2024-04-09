#pragma once

#include "t3/hal/core.h"


typedef double time_base_t;
typedef uint64_t ticks_t;
typedef unsigned int frame_t;


#ifdef HAL_CAPS_TIME

extern ticks_t hal_get_ticks();
extern void hal_sleep(uint64_t ticks);


#endif