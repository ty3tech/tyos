
#pragma once

#include "t3/core.h"
#include "t3/time.h"
#include "t3/hal/time.h"
#include "t3/component.h"


#if OS_CAPS(CORE_TIME)


#define HZ_PER_S 60

#ifndef HAL_TICKS_PER_SEC
#error HAL_TICKS_PER_SEC is not defined
#endif
#define TICKS_PER_SEC HAL_TICKS_PER_SEC
#define TICKS_PER_MS (HAL_TICKS_PER_SEC / 1000)
#define TICKS_PER_US (HAL_TICKS_PER_SEC / 1000000)

#define TICKS_FROM_US(us) ((us) * TICKS_PER_US)
#define TICKS_FROM_MS(ms) ((ms) * TICKS_PER_MS)
#define TICKS_FROM_SEC(sec) ((sec) * TICKS_PER_SEC)
#define TICKS_FROM_MIN(min) ((min) * 60 * TICKS_PER_SEC)
#define TICKS_FROM_HOUR(hour) ((hour) * 3600 * TICKS_PER_SEC)
#define TICKS_TO_US(ticks) ((ticks) / TICKS_PER_US)
#define TICKS_TO_MS(ticks) ((ticks) / TICKS_PER_MS)
#define TICKS_TO_SEC(ticks) ((ticks) / TICKS_PER_SEC)
#define TICKS_TO_MIN(ticks) ((ticks) / (60 * TICKS_PER_SEC))
#define TICKS_TO_HOUR(ticks) ((ticks) / (3600 * TICKS_PER_SEC))

typedef float freq_base_t;
#if OS_CAPS(CORE_PLOT)
#include "t3/plot.h"
extern plot_t freq_curve;
#endif


typedef enum {
    FREQ_PREC_HZ = 1,
    FREQ_PREC_KHZ = 1000,
    FREQ_PREC_MHZ = 1000000,
    FREQ_PREC_GHZ = 1000000000,
} freq_prec_t;



#define TIMED_ARGS_NONE ((timed_args_t){0})
#define TIMED_ARGS_TICKS(_n) ((timed_args_t){.ticks = _n})
#define TIMED_ARGS_US(_n) ((timed_args_t){.ticks = time_convert(_n, TIME_PREC_US, TIME_PREC_TICKS)})
#define TIMED_ARGS_MS(_n) ((timed_args_t){.ticks = time_convert(_n, TIME_PREC_MS, TIME_PREC_TICKS)})
#define TIMED_ARGS_SEC(_n) ((timed_args_t){.ticks = time_convert(_n, TIME_PREC_S, TIME_PREC_TICKS)})
#define TIMED_ARGS_FRAME(_n) ((timed_args_t){.frame = _n})
#define TIMED_ARGS_COUNT(_n) ((timed_args_t){.count = _n})
#define TIMED_ARGS_PREDICATE(_n) ((timed_args_t){.predicate = _n})
#define TIMED_ARGS_PULSE(_n) ((timed_args_t){.pulse_addr = _n})

#define FREQ_GHZ(n) (n * FREQ_PREC_GHZ)
#define FREQ_MHZ(n) (n * FREQ_PREC_MHZ)
#define FREQ_KHZ(n) (n * FREQ_PREC_KHZ)
#define FREQ_HZ(n) (n * FREQ_PREC_HZ)

typedef struct {
    freq_base_t base;
    freq_prec_t prec;
} prec_freq_t;


typedef struct {
    time_base_t base;
    time_prec_t prec;
} ptime_t;

typedef struct {
    ticks_t start;
    ticks_t length;
    time_measure_t measure;
} timespan_t;

typedef struct {
    bool has_value;
    ticks_t value;
} nullable_ticks_t;

typedef struct {
    int16_t year;    ///< 0..4095
    int8_t month;    ///< 1..12, 1 is January
    int8_t day;      ///< 1..28,29,30,31 depending on month
    int8_t dotw;     ///< 0..6, 0 is Sunday
} date_t;

typedef struct {
    int8_t hour;     ///< 0..23
    int8_t min;      ///< 0..59
    int8_t sec;      ///< 0..59
} rtime_t;

// TODO: how to import primitive types from port sdk and have them available
// at the top level common lib?
#if !CFG_PORT_IMPL_DATETIME
// typedef struct {
//     int16_t year;    ///< 0..4095
//     int8_t month;    ///< 1..12, 1 is January
//     int8_t day;      ///< 1..28,29,30,31 depending on month
//     int8_t dotw;     ///< 0..6, 0 is Sunday
//     int8_t hour;     ///< 0..23
//     int8_t min;      ///< 0..59
//     int8_t sec;      ///< 0..59
// } datetime_t;
#endif

#define ASYNC_ALARM_ALLOW_PAST_TIME 1
#define ASYNC_ALARM_SLIDING_DELAY 2
#define ASYNC_ALARM_AUTO_REPEAT 4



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



//**** TIME ****//
void time_init();
ticks_t get_ticks();
frame_t get_frame();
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
#if !CFG_PORT_IMPL_SLEEP_MS
void sleep_ms(len_t ms);
#endif
#if !CFG_PORT_IMPL_SLEEP_US
void sleep_us(llen_t us);
#endif
void wait_ticks(ticks_t ticks);
void wait_time(time_base_t time, time_prec_t prec);
void wait_ms(time_base_t ms);
void wait_us(time_base_t us);
void wait_sec(time_base_t sec);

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




//**** ASYNC_ALARM ****//
code_t async_alarm_init(async_alarm_t *self, async_alarm_callback_t callback, void *state);
code_t async_alarm_start_abs(async_alarm_t *self, ticks_t abs_time);
code_t async_alarm_start_rel(async_alarm_t *self, ticks_t rel_start);
code_t async_alarm_start(async_alarm_t *self, ticks_t start_time, time_measure_t measure);
ticks_t async_alarm_hal_callback(async_alarm_t *alarm);
void async_alarm_cancel(async_alarm_t *self);
void async_alarm_dispose(async_alarm_t *self);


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


//**** TIMED_FUNC ****//
#if OS_CAPS(CORE_TIMED_FUNCS)
extern code_t timed_func_init(timed_func_t *self, timed_trigger_type_t trigger_type, timed_args_t trigger_arg, 
    timed_repeat_type_t repeat_type, timed_args_t repeat_args, 
    void (*func)(timed_func_t *timer), void *state);
extern void timed_func_reset(timed_func_t *self);
extern id32_t timed_func_register(timed_func_t *self);
extern id32_t timed_func_reregister(id32_t id, timed_func_t *self);
extern code_t timed_func_stop(id32_t func_id);
extern int timed_func_compare(datatype_comparison_t *compare);
extern bool timed_func_is_ready(timed_func_t *timer);
extern uint32_t timed_func_calc_score(timed_func_t *timer);
extern code_t time_funcs_set_log(component_log_t *log);
#endif

#else

#define FREQ_GHZ(n) (n * 1000000000)
#define FREQ_MHZ(n) (n * 1000000)
#define FREQ_KHZ(n) (n * 1000)
#define FREQ_HZ(n) (n)

#endif
