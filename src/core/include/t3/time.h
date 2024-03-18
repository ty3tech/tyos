#pragma once

#include "t3/core.h"

#define HZ_PER_S 60

typedef float freq_base_t;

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

typedef double time_base_t;
typedef uint64_t ticks_t;
typedef uint32_t frame_t;

typedef enum {
    TIME_PREC_S = 1,
    TIME_PREC_MS = 1000,
    TIME_PREC_US = 1000000,
    TIME_PREC_NS = 1000000000,
} time_prec_t;

static const time_prec_t TICKS_PREC = TIME_PREC_US;

typedef struct {
    time_base_t base;
    time_prec_t prec;
} prec_time_t;

typedef struct {
    time_base_t start;
    time_base_t length;
    time_prec_t prec; // necessary?
} timespan_t;

typedef struct {
    time_prec_t prec;
    ticks_t start;
    ticks_t ticks;
    ticks_t stop;
    frame_t last_frame;
    frame_t total_frames;
    time_base_t elapsed;
    time_base_t total_elapsed;
    bool is_running;
} stopwatch_t;

typedef struct {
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


//**** TIME ****//
time_base_t ns_to_s(time_base_t ns);
time_base_t us_to_s(time_base_t us);
time_base_t ms_to_s(time_base_t ms);
time_base_t s_to_ns(time_base_t s);
time_base_t s_to_us(time_base_t s);
time_base_t s_to_ms(time_base_t s);
time_base_t convert_time(time_base_t time, time_prec_t from, time_prec_t to);
prec_time_t convert_ptime(prec_time_t time, time_prec_t to);
time_base_t ticks_to_s(ticks_t ticks);
ticks_t get_ticks();

//**** FREQ ****//
prec_freq_t ptime_to_freq(prec_time_t time);
freq_base_t time_to_freq(time_base_t time, time_prec_t time_prec, freq_prec_t freq_prec);
prec_time_t pfreq_to_time(prec_freq_t freq);
prec_time_t freq_to_time(freq_base_t freq, freq_prec_t prec);
freq_base_t convert_freq(freq_base_t freq, freq_prec_t from, freq_prec_t to);
prec_freq_t convert_pfreq(prec_freq_t freq, freq_prec_t to);

//**** STOPWATCH ****//
void stopwatch_reset(stopwatch_t *self);
stopwatch_t *stopwatch_create(time_prec_t prec, bool auto_start);
void stopwatch_start(stopwatch_t *self);
void stopwatch_stop(stopwatch_t *self);
void stopwatch_pause(stopwatch_t *self, bool is_paused);
time_base_t stopwatch_convert_to(stopwatch_t *self, time_base_t time, time_prec_t to);
time_base_t stopwatch_convert_from(stopwatch_t *self, time_base_t time, time_prec_t from);
time_base_t stopwatch_convert_now(stopwatch_t *self, time_prec_t to);
time_base_t stopwatch_ticks_elapsed(stopwatch_t *self, ticks_t since);
void stopwatch_update(stopwatch_t *self);
time_base_t stopwatch_now(stopwatch_t *self);
time_base_t stopwatch_timer_remaining(stopwatch_timer_t *self);

//**** TIMER ****//
stopwatch_timer_t *stopwatch_create_timer(stopwatch_t *self, time_base_t duration, time_prec_t prec, bool auto_start);
bool stopwatch_timer_is_running(stopwatch_timer_t *self);
void stopwatch_timer_start(stopwatch_timer_t *self);
void stopwatch_timer_stop(stopwatch_timer_t *self);
void stopwatch_timer_reset(stopwatch_timer_t *self);
bool stopwatch_timer_has_elapsed(stopwatch_timer_t *self);

//**** COUNTER ****//
counter_t *stopwatch_create_counter(stopwatch_t *self);
float counter_per_second(counter_t *self);
void counter_end(counter_t *self);
void counter_reset(counter_t *self);
