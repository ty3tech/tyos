
#pragma once

#include "t3/core.h"
#include "t3/time.h"
#include "t3/hal/time.h"


#if OS_CAPS(CORE_TIME)


#define HZ_PER_S 60

#ifndef HAL_TICKS_PER_SEC
#error HAL_TICKS_PER_SEC is not defined
#endif
#define TICKS_PER_SEC HAL_TICKS_PER_SEC

typedef float freq_base_t;
#if OS_CAPS(CORE_PLOT)
#include "t3/plot.h"
extern plot_t freq_curve;
#endif

typedef struct __timed_func timed_func_t;
typedef void (*timed_func_handler_t)(timed_func_t *timer);
typedef bool (*timed_func_predicate_t)(timed_func_t *timer);


typedef enum {
    FREQ_PREC_HZ = 1,
    FREQ_PREC_KHZ = 1000,
    FREQ_PREC_MHZ = 1000000,
    FREQ_PREC_GHZ = 1000000000,
} freq_prec_t;

typedef enum {
    // no trigger, will not run
    TIMED_TRIGGER_NONE,
    // trigger as soon as possible
    TIMED_TRIGGER_IMMEDIATE,
    // trigger after the specified delay
    TIMED_TRIGGER_DELAY,
    // trigger at the specified time
    TIMED_TRIGGER_TIME,
    // trigger after the specified number of frames
    TIMED_TRIGGER_REL_FRAME,
    // trigger on the specified absolute frame
    TIMED_TRIGGER_ABS_FRAME,
    // triggers when the corresponding pulse addr reads non-zero
    TIMED_TRIGGER_PULSE,
    // triggers when the predicate returns true
    TIMED_TRIGGER_PREDICATE,
} timed_trigger_type_t;

typedef enum {
    // do not repeat
    TIMED_REPEAT_NONE,
    // repeat again after finishing
    TIMED_REPEAT_ONCE,
    // repeats while countdown is non-zero, decrementing countdown each run
    TIMED_REPEAT_COUNTDOWN,
    // repeats after the specified delay
    TIMED_REPEAT_DELAY,
    // repeats at the specified time
    TIMED_REPEAT_TIME,
    // repeats after the specified number of frames
    TIMED_REPEAT_REL_FRAME,
    // repeats at the specified frame
    TIMED_REPEAT_ABS_FRAME,
    // only repeats if the corresponding pulse addr reads non-zero
    TIMED_REPEAT_PULSE,
    // only repeats if the predicate returns true
    TIMED_REPEAT_TIME_PREDICATE,
} timed_repeat_type_t;

typedef union {
    ticks_t ticks;
    frame_t frame;
    len_t count;
    bool (*predicate)(timed_func_t *timer);
    void *pulse_addr;
} timed_args_t;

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

typedef struct __timed_func {
    id32_t id;
    priority_t priority;
#if HAL_CAPS(MULTICORE)
#if BOARD_CPU_COUNT > 1
    cpu_id_t cpu_id;
#endif
    inst_num_t core_num;
#endif
    timed_func_handler_t callback; // TODO: rename to handler or callback
    timed_trigger_type_t trigger_type;
    timed_repeat_type_t repeat_type;
    timed_args_t trigger;
    timed_args_t repeat;
    void *state;
} timed_func_t;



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
#if !CFG_PORT_IMPL_SLEEP_MS
void sleep_ms(len_t ms);
#endif
#if !CFG_PORT_IMPL_SLEEP_US
void sleep_us(llen_t us);
#endif
void wait_ticks(ticks_t ticks);
void wait_time(time_base_t time, time_prec_t prec);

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




//======== ASYNC_ALARM ========//
void async_alarm_init(async_alarm_t *self, async_alarm_callback_t callback, void *state);
code_t async_alarm_set_abs(async_alarm_t *self, ticks_t abs_time);
code_t async_alarm_set_rel(async_alarm_t *self, ticks_t rel_start);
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
extern code_t timed_func_init(timed_func_t *self, timed_trigger_type_t trigger_type, timed_args_t trigger_arg, 
    timed_repeat_type_t repeat_type, timed_args_t repeat_args, 
    void (*func)(timed_func_t *timer), void *state);
extern void timed_func_reset(timed_func_t *self);
extern id32_t timed_func_register(timed_func_t *self);
extern id32_t timed_func_reregister(id32_t id, timed_func_t *self);
extern code_t timed_func_stop(id32_t func_id);


#else

#define FREQ_GHZ(n) (n * 1000000000)
#define FREQ_MHZ(n) (n * 1000000)
#define FREQ_KHZ(n) (n * 1000)
#define FREQ_HZ(n) (n)

#endif
