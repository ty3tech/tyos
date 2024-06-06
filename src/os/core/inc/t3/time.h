#ifdef T3_MOD_CORE_TIME

#pragma once

#include "t3/core.h"
#include "t3/hal/time.h"

#define HZ_PER_S 60
#ifndef HAL_TICKS_PER_SEC
#define HAL_TICKS_PER_SEC 1000000
#endif

typedef float freq_base_t;
#ifdef T3_MOD_CORE_PLOT
#include "t3/plot.h"
extern plot_t freq_curve;
#endif

typedef enum {
    FREQ_PREC_HZ = 1,
    FREQ_PREC_KHZ = 1000,
    FREQ_PREC_MHZ = 1000000,
    FREQ_PREC_GHZ = 1000000000,
} freq_prec_t;

typedef struct {
    freq_base_t base;
    freq_prec_t prec;
} prec_freq_t;


typedef enum {
    TIME_PREC_S = 1,
    TIME_PREC_MS = 1000,
    TIME_PREC_US = 1000000, 
    TIME_PREC_TICKS = HAL_TICKS_PER_SEC,
    TIME_PREC_NS = 1000000000,
} time_prec_t;

typedef struct {
    time_base_t base;
    time_prec_t prec;
} ptime_t;

typedef struct {
    ticks_t start;
    ticks_t length;
} timespan_t;

typedef struct {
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

typedef struct {
    char *name;
    stopwatch_t *clock;
    timespan_t duration;
    bool is_running;
} stopwatch_timer_t;

typedef struct {
    stopwatch_t *clock;
    time_base_t start;
    uint32_t count;
    time_base_t end;
} counter_t;

#ifdef HAL_CAPS_TIME

//**** TIME ****//
void time_init();
ticks_t get_ticks();
time_base_t time_elapsed(time_base_t start, time_base_t end, time_prec_t from, time_prec_t to);
time_base_t time_convert(time_base_t time, time_prec_t from, time_prec_t to);
time_base_t ns_to_s(time_base_t ns);
time_base_t us_to_s(time_base_t us);
time_base_t ms_to_s(time_base_t ms);
time_base_t s_to_ns(time_base_t s);
time_base_t s_to_us(time_base_t s);
time_base_t s_to_ms(time_base_t s);
ticks_t to_ticks(time_base_t time, time_prec_t prec);
time_base_t from_ticks(ticks_t ticks, time_prec_t prec);

//**** SLEEP DELAY FUNCTIONS ****//
void sleep_time(time_base_t time, time_prec_t prec);
void sleep_ticks(ticks_t ticks);

//**** PREC TIME ****//
void ptime_convert(ptime_t *from, ptime_t *to);
void ptime_elapsed(ptime_t *start, ptime_t *end, ptime_t *to);
void ptime_sub(ptime_t *self, ptime_t *other);
void ptime_add(ptime_t *self, ptime_t *other);

//**** FREQ ****//
prec_freq_t ptime_to_freq(ptime_t time);
freq_base_t time_to_freq(time_base_t time, time_prec_t time_prec, freq_prec_t freq_prec);
ptime_t pfreq_to_time(prec_freq_t freq);
ptime_t freq_to_time(freq_base_t freq, freq_prec_t prec);
freq_base_t convert_freq(freq_base_t freq, freq_prec_t from, freq_prec_t to);
prec_freq_t convert_pfreq(prec_freq_t freq, freq_prec_t to);
float freq_get_curve(float freq);

//**** TIMESPAN ****//
timespan_t *timespan_create(time_base_t start, time_base_t duration, time_prec_t prec);
ticks_t timespan_end(timespan_t *self);

//**** STOPWATCH ****//
stopwatch_t *stopwatch_create(time_prec_t prec, bool auto_start);
stopwatch_t *stopwatch_init(stopwatch_t *self, time_prec_t prec, bool auto_start);
void stopwatch_start(stopwatch_t *self);
void stopwatch_stop(stopwatch_t *self);
void stopwatch_pause(stopwatch_t *self, bool is_paused);
void stopwatch_reset(stopwatch_t *self);
time_base_t stopwatch_convert_to(stopwatch_t *self, time_base_t time, time_prec_t to);
time_base_t stopwatch_convert_from(stopwatch_t *self, time_base_t time, time_prec_t from);
time_base_t stopwatch_convert_now(stopwatch_t *self, time_prec_t to);
ticks_t stopwatch_ticks_elapsed(stopwatch_t *self, ticks_t since);
void stopwatch_update(stopwatch_t *self);
ticks_t stopwatch_timer_remaining(stopwatch_timer_t *self);

//**** TIMER ****//
stopwatch_timer_t *stopwatch_timer_create(stopwatch_t *self, char *name, time_base_t duration, time_prec_t prec, bool auto_start);
stopwatch_timer_t *stopwatch_timer_init(stopwatch_timer_t *self, stopwatch_t *clock, char *name, time_base_t duration, time_prec_t prec, bool auto_start);
bool stopwatch_timer_is_running(stopwatch_timer_t *self);
void stopwatch_timer_start(stopwatch_timer_t *self);
void stopwatch_timer_stop(stopwatch_timer_t *self);
void stopwatch_timer_reset(stopwatch_timer_t *self);
bool stopwatch_timer_has_elapsed(stopwatch_timer_t *self);
time_base_t stopwatch_now(stopwatch_t *self);

//**** COUNTER ****//
counter_t *stopwatch_create_counter(stopwatch_t *self);
float counter_per_second(counter_t *self);
void counter_end(counter_t *self);
void counter_reset(counter_t *self);

#endif

#endif