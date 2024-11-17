#pragma once 


#include "t3_common.h"


#if OS_CAPS(CORE_TIME)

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

#endif