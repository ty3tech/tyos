#pragma once

#include "t3/core.h"

typedef float prec_time_t;
typedef uint64_t ticks_t;
typedef uint32_t frame_t;

typedef enum {
    TIME_PRECISION_NS = 1000000000,
    TIME_PRECISION_US = 1000000,
    TIME_PRECISION_MS = 1000,
    TIME_PRECISION_S = 1,
} time_precisions_t;

static const time_precisions_t TICKS_PREC;

typedef struct {
    time_precisions_t precision;
    ticks_t start;
    ticks_t ticks;
    ticks_t stop;
    frame_t last_frame;
    frame_t total_frames;
    prec_time_t elapsed;
    prec_time_t total_elapsed;
    bool is_running;
} stopwatch_t;

typedef struct {
    stopwatch_t *clock;
    prec_time_t duration;
    prec_time_t start;
} stopwatch_timer_t;


float ns_to_s(float ns);
float us_to_s(float us);
float ms_to_s(float ms);
float s_to_ns(float s);
float s_to_us(float s);
float s_to_ms(float s);
float convert_time(float time, time_precisions_t from, time_precisions_t to);
float ticks_to_s(ticks_t ticks);
ticks_t get_ticks();

void stopwatch_reset(stopwatch_t *self);
stopwatch_t *stopwatch_create(time_precisions_t precision);
void stopwatch_start(stopwatch_t *self);
void stopwatch_stop(stopwatch_t *self);
void stopwatch_pause(stopwatch_t *self, bool is_paused);
static prec_time_t __get_elapsed(stopwatch_t *self, ticks_t since);
void stopwatch_update(stopwatch_t *self);

stopwatch_timer_t *stopwatch_create_timer(stopwatch_t *self, prec_time_t duration, bool auto_start);
bool stopwatch_timer_is_running(stopwatch_timer_t *self);
void stopwatch_timer_start(stopwatch_timer_t *self);
void stopwatch_timer_stop(stopwatch_timer_t *self);
void stopwatch_timer_reset(stopwatch_timer_t *self);

