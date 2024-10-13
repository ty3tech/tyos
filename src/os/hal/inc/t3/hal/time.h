#pragma once

#include "t3/hal/core.h"

#ifndef HAL_TICKS_PER_SEC
#define HAL_TICKS_PER_SEC 1000000
#endif


struct __async_alarm;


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

/**
 * \param alarm the alarm that has elapsed
 * \return <0 to reschedule the same alarm this many us from the time the alarm was previously scheduled to fire
 * \return >0 to reschedule the same alarm this many us from the time this method returns
 * \return 0 to not reschedule the alarm
 */
typedef ticks_t (*async_alarm_callback_t)(struct __async_alarm *alarm);

typedef struct __async_alarm {
    inst_num_t id;
    async_alarm_callback_t callback;
    void *state;
    void *impl;
    flags8_t flags;
} async_alarm_t;



#ifdef HAL_CAPS_TIME


extern void hal_time_init();
extern ticks_t hal_get_ticks();
extern void hal_sleep(ticks_t ticks);
extern void hal_wait_ticks(ticks_t us);

extern void hal_async_alarm_init(struct __async_alarm *alarm);
extern code_t hal_async_alarm_set(struct __async_alarm *alarm, ticks_t delay);
extern void hal_async_alarm_cancel(struct __async_alarm *alarm);
extern void hal_async_alarm_dispose(struct __async_alarm *alarm);

#endif