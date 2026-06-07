#pragma once

#include "t3/hal/core.h"
#include "t3/time.h"



#if HAL_CAPS(TIME)

#if OS_CAPS(SYS_SYSTICK) && CFG_SYS_SYSTICK_HZ == 0
#error "CFG_SYS_SYSTICK_HZ must be set to a non-zero value when CFG_SYS_SYSTICK_ENABLED is enabled"
#endif


typedef struct __timed_func timed_func_t;
typedef void (*timed_func_handler_t)(timed_func_t *timer);
typedef bool (*timed_func_predicate_t)(timed_func_t *timer);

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


extern code_t hal_time_init();

extern ticks_t hal_get_ticks();
extern void hal_sleep_sec(time_base_t seconds);
extern void hal_sleep_ms(uint32_t ms);
extern void hal_sleep_us(uint64_t us);
extern void hal_sleep_ticks(ticks_t ticks);
extern void hal_sleep_until(time_measure_t measurement, ticks_t ticks);
extern void hal_wait_ticks(ticks_t ticks);

extern void hal_async_alarm_init(struct __async_alarm *alarm);
extern code_t hal_async_alarm_set(struct __async_alarm *alarm, ticks_t start, time_measure_t time_measure);
extern void hal_async_alarm_cancel(struct __async_alarm *alarm);
extern void hal_async_alarm_dispose(struct __async_alarm *alarm);

#endif