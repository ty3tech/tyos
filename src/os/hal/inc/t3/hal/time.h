#pragma once

#include "t3/hal/core.h"

#ifndef HAL_TICKS_PER_SEC
#define HAL_TICKS_PER_SEC 1000000
#endif

typedef enum {
    TIME_PREC_S = 1,
    TIME_PREC_MS = 1000,
    TIME_PREC_US = 1000000, 
    TIME_PREC_TICKS = HAL_TICKS_PER_SEC,
    TIME_PREC_NS = 1000000000,
} time_prec_t;

typedef struct __stopwatch {
    time_prec_t prec;
    ticks_t start;
    ticks_t ticks;
    ticks_t stop;
    frame_t last_frame;
    frame_t cur_frame;
    ticks_t elapsed_ticks;
    time_base_t elapsed;
    time_base_t total_elapsed;
    bool is_running;
} stopwatch_t;


#ifdef HAL_CAPS_TIME


extern void hal_time_init();
extern ticks_t hal_get_ticks();
extern void hal_sleep(ticks_t ticks);


#endif