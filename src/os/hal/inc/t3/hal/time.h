#pragma once

#include "t3/hal/core.h"





#ifdef HAL_CAPS_TIME

extern void hal_time_init();
extern ticks_t hal_get_ticks();
extern void hal_sleep(ticks_t ticks);


#endif