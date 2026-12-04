
#include "t3_common.h"
#include "t3/core/time.h"
#include "t3/math.h"
#include "t3/core/log.h"
#include "t3/hal/time.h"
#include "t3/hal/cpu.h"


#if OS_CAPS(CORE_TIME)

#if OS_CAPS(CORE_PLOT)
plot_t freq_curve = {
    .pts = (plot_pt_t[]) { { .x = 0, .y = 0 }, { .x = 5000, .y = 1 } },
    .size = 2,
};
#endif


/**** TIME FUNCTIONS */
void time_init() {
    hal_time_init();
}

time_base_t ns_to_s(time_base_t ns) {
    return ns / TIME_PREC_NS;
}

time_base_t us_to_s(time_base_t us) {
    return us / TIME_PREC_US;
}

time_base_t ms_to_s(time_base_t ms) {
    return ms / TIME_PREC_MS;
}

time_base_t s_to_ns(time_base_t s) {
    return s * TIME_PREC_NS;
}

time_base_t s_to_us(time_base_t s) {
    return s * TIME_PREC_US;
}

time_base_t s_to_ms(time_base_t s) {
    return s * TIME_PREC_MS;
}

ticks_t to_ticks(time_base_t time, time_prec_t prec) {
    return (ticks_t)time_convert(time, prec, TIME_PREC_TICKS);
}

time_base_t from_ticks(ticks_t ticks, time_prec_t prec) {
    return time_convert(ticks, TIME_PREC_TICKS, prec);
}

WEAK ticks_t get_ticks() {
    return hal_get_ticks();
    // return get_absolute_time()._private_us_since_boot;
}

WEAK frame_t get_frame() {
    static frame_t frame = 0;
    return frame++;
}

time_base_t time_elapsed(time_base_t start, time_base_t end, time_prec_t from, time_prec_t to) {
    return time_convert(end - start, from, to);
}

time_base_t time_convert(time_base_t time, time_prec_t from, time_prec_t to) {
    if ((uint64_t)from == (uint64_t)to) {
        return (time_base_t)time;
    } else {
        return (time_base_t)time * ((time_base_t)to / (time_prec_t)from);
    }
}



//**** PREC TIME FUNCTIONS ****//
void ptime_add(ptime_t *self, ptime_t *other) {
    self->base += time_convert(other->base, other->prec, self->prec);
}

void ptime_sub(ptime_t *self, ptime_t *other) {
    self->base -= time_convert(other->base, other->prec, self->prec);
}

void ptime_elapsed(ptime_t *start, ptime_t *end, ptime_t *to) {
    to->base = time_convert(end->base, end->prec, to->prec) - time_convert(start->base, start->prec, to->prec);
}

void ptime_convert(ptime_t *from, ptime_t *to) {
    if (from->prec == to->prec) {
        to->base = from->base;
    } else {
        to->base = time_convert(from->base, from->prec, to->prec);
    }
}



//**** SLEEP DELAY FUNCTIONS ****//
WEAK void hal_sleep_sec(time_base_t seconds) {
    hal_sleep_ticks(time_convert(seconds, TIME_PREC_S, TIME_PREC_TICKS));
}
WEAK void hal_sleep_ms(uint32_t ms) {
    hal_sleep_ticks(time_convert(ms, TIME_PREC_MS, TIME_PREC_TICKS));
}
WEAK void hal_sleep_us(uint64_t us) {
    hal_sleep_ticks(time_convert(us, TIME_PREC_US, TIME_PREC_TICKS));
}
WEAK void hal_wait_ticks(ticks_t ticks) {
    for (ticks_t start = hal_get_ticks(); hal_get_ticks() - start < ticks; ) {
        nop();
    }
}
// WEAK void hal_wait_ticks(ticks_t ticks) {
//     for (ticks_t i = 0; i < ticks; i++) {
//         nop(); // yield to allow other tasks to run?
//     }
// }
WEAK void hal_sleep_ticks(ticks_t ticks) {
    hal_wait_ticks(ticks);
}
WEAK void hal_sleep_until(time_measure_t measurement, ticks_t ticks) {
    if (measurement == TIME_MEASURE_ABSOLUTE) {
        hal_sleep_ticks(ticks - get_ticks());
    } else {
        hal_sleep_ticks(ticks);
    }
}

WEAK void sleep_sec(time_base_t seconds) {
    hal_sleep_sec(seconds);
}

WEAK void sleep_ticks(ticks_t ticks) {
    hal_sleep_ticks(ticks);
}

WEAK void sleep_time(time_base_t time, time_prec_t prec) {
    hal_sleep_ticks(time_convert(time, prec, TIME_PREC_TICKS));
}

WEAK void sleep_until(time_measure_t measurement, ticks_t ticks) {
    hal_sleep_until(measurement, ticks);
}

#if !CFG_PORT_IMPL_SLEEP_MS
WEAK void sleep_ms(len_t ms) {
    hal_sleep_ms(ms);
}
#endif

#if !CFG_PORT_IMPL_SLEEP_US
WEAK void sleep_us(llen_t us) {
    hal_sleep_ticks(time_convert(us, TIME_PREC_US, TIME_PREC_TICKS));
}
#endif

void wait_ticks(ticks_t ticks) {
    if (ticks == 0) {
        return; // no need to wait
    }
    hal_wait_ticks(ticks);
}

void wait_time(time_base_t time, time_prec_t prec) {
    wait_ticks(time_convert(time, prec, TIME_PREC_TICKS));
}

void wait_ms(time_base_t ms) {
    wait_time(ms, TIME_PREC_MS);
}

void wait_us(time_base_t us) {
    wait_time(us, TIME_PREC_US);
}

void wait_sec(time_base_t sec) {
    wait_time(sec, TIME_PREC_S);
}


//**** FREQUENCY FUNCTIONS ****//
freq_base_t time_to_freq(time_base_t time, time_prec_t time_prec, freq_prec_t freq_prec) {
    if ((uint32_t)time_prec == (uint32_t)freq_prec) {
        return 1.0f / time;
    } else {
        return (1.0f / time) * (time_prec / (time_base_t)freq_prec);
    }
}

ptime_t pfreq_to_time(prec_freq_t freq) {
    return (ptime_t) {
        .base = 1 / freq.base,
        .prec = (time_prec_t)freq.prec
    };
}

ptime_t freq_to_time(freq_base_t freq, freq_prec_t prec) {
    return (ptime_t) {
        .base = 1 / freq,
        .prec = (time_prec_t)prec
    };
}

freq_base_t convert_freq(freq_base_t freq, freq_prec_t from, freq_prec_t to) {
    if (from == to) {
        return freq;
    } else {
        return freq * ((freq_base_t)to / from);
    }
}

prec_freq_t convert_pfreq(prec_freq_t freq, freq_prec_t to) {
    if (freq.prec == to) {
        return freq;
    } else {
        return (prec_freq_t) { 
            .prec = freq.prec, 
            .base = freq.base * ((freq_base_t)to / freq.prec) 
        };
    }
}

prec_freq_t ptime_to_freq(ptime_t time) {
    return (prec_freq_t) {
        .base = 1 / time.base,
        .prec = (freq_prec_t)time.prec
    };
}

#if OS_CAPS(CORE_PLOT)
float freq_get_curve(float freq) {
    return plot_get_value(&freq_curve, freq);
}
#endif


//**** TIMESPAN FUNCTIONS ****//
timespan_t *timespan_create(time_base_t start, time_base_t length, time_prec_t prec) {
    timespan_t *self = (timespan_t*)mem->alloc(sizeof(timespan_t));
    self->start = start != 0 ? (ticks_t)time_convert(start, prec, TIME_PREC_TICKS) : 0;
    self->length = (ticks_t)time_convert(length, prec, TIME_PREC_TICKS);
    return self;
}

ticks_t timespan_end(timespan_t *self) {
    return self->start + self->length;
}



/**** STOPWATCH FUNCTIONS */
void stopwatch_reset(stopwatch_t *self) {
    self->prev_ticks = 0;
    self->start = 0;
    self->ticks = 0;
    self->stop = 0;
    self->elapsed_ticks = 0;
    self->elapsed = 0;
    self->total_elapsed = 0;
    self->frame = 0;
}

stopwatch_t *stopwatch_create(time_prec_t prec, bool auto_start) {
    stopwatch_t *self = (stopwatch_t*)mem->alloc(sizeof(stopwatch_t));
    return stopwatch_init(self, prec, auto_start);
}

stopwatch_t *stopwatch_init(stopwatch_t *self, time_prec_t prec, bool auto_start) {
    self->is_running = false;
    self->owner = NULL;
    self->prec = prec;
    stopwatch_reset(self);

    if (auto_start) {
        stopwatch_start(self);
    }

    return self;
}

void stopwatch_start(stopwatch_t *self) {
    self->stop = 0;
    self->start = get_ticks();
    if (self->start < 1) {
        // to ensure update works
        self->start = 1; 
    }
    self->ticks = self->start;
    self->is_running = true;
}

void stopwatch_stop(stopwatch_t *self) {
    self->is_running = false;
    self->stop = get_ticks();
}

void stopwatch_pause(stopwatch_t *self, bool is_paused) {
    self->is_running = is_paused;
}

ticks_t stopwatch_ticks_elapsed(stopwatch_t *self, ticks_t since) {
    if (since > self->ticks) {
        error(CODE_INVALID_PARAM, "stopwatch_ticks_elapsed: since is greater than current ticks");
        return 0;
    }
    return self->ticks - since;
}

bool stopwatch_has_elapsed(stopwatch_t *self, time_base_t time, time_prec_t prec) {
    return time_convert(time, prec, self->prec) <= self->total_elapsed;
}

time_base_t stopwatch_convert_to(stopwatch_t *self, time_base_t time, time_prec_t to) {
    return time_convert(time, self->prec, to);
}

time_base_t stopwatch_convert_from(stopwatch_t *self, time_base_t time, time_prec_t from) {
    return time_convert(time, from, self->prec);
}

time_base_t stopwatch_convert_now(stopwatch_t *self, time_prec_t to) {
    return time_convert(stopwatch_now(self), self->prec, to);
}

void stopwatch_update(stopwatch_t *self) {
    if (self->start > 0 && self->is_running) {
        self->prev_ticks = self->ticks;
        self->ticks = hal_get_ticks();
        
        if (self->ticks < self->prev_ticks) {
            error(CODE_INVALID_STATE, "stopwatch_update: ticks went backwards");
            self->elapsed_ticks = 0;
            self->elapsed = 0;
        } else {
            self->elapsed_ticks = stopwatch_ticks_elapsed(self, self->prev_ticks);
            self->elapsed = stopwatch_convert_from(self, self->elapsed_ticks, TIME_PREC_TICKS);
            self->total_elapsed = stopwatch_convert_from(self, stopwatch_ticks_elapsed(self, self->start), TIME_PREC_TICKS);
        }
        self->frame++;
    }
}

time_base_t stopwatch_now(stopwatch_t *self) {
    // TODO: calc this on demand?
    return self->total_elapsed;
    // return time_convert(self->ticks, TIME_PREC_TICKS, self->prec);
}





// static ticks_t __async_alarm_callback(id32_t id, void *state) {
//     async_alarm_t *self = state;

//     if (self->callback != NULL) {
//         ticks_t repeat = self->callback(self);

//         if (repeat != 0) {
//             return repeat;
//         }
//     } else {
//         error(CODE_NULL_REF, "async_alarm[%u]: callback is NULL", self->id);
//     }

//     self->id = 0;
//     return 0;
// }

IDGEN_CREATE(async_alarm);


//======== ASYNC_ALARM ========//
code_t async_alarm_init(async_alarm_t *self, async_alarm_callback_t callback, void *state) {
    validate_not_null(self);

    // TODO: should callback be required? if not, we should allow the user to set it later and just have a default callback that does nothing
    self->callback = callback;
    self->state = state;
    self->id = INST_NUM_INVALID;
    self->impl = NULL;
    self->next_run_abs = 0;
    hal_async_alarm_init(self);
    if (self->id == INST_NUM_INVALID) {
        self->id = IDGEN_NEXT(async_alarm);
    }
    return CODE_SUCCESS;
}

code_t async_alarm_start_abs(async_alarm_t *self, ticks_t abs_start) {
    validate_not_null(self, self->callback);
    // if (self->id != INST_NUM_INVALID) {
    //     async_alarm_cancel(self);
    // }
    code_t result = hal_async_alarm_set(self, abs_start, TIME_MEASURE_ABSOLUTE);

    if (result != CODE_SUCCESS) {
        error(result, "async_alarm_start_abs: failed to set alarm");
    } else {
        self->next_run_abs = abs_start;
    }
    return result;
}

code_t async_alarm_start_rel(async_alarm_t *self, ticks_t rel_start) {
    validate_not_null(self, self->callback);
    
    code_t result = hal_async_alarm_set(self, rel_start, TIME_MEASURE_RELATIVE);
    if (result != CODE_SUCCESS) {
        error(result, "async_alarm_start_rel: failed to set alarm");
    } else {
        self->next_run_abs = hal_get_ticks() + rel_start;
    }
    return result;
}

code_t async_alarm_start(async_alarm_t *self, ticks_t start_time, time_measure_t measure) {
    if (measure == TIME_MEASURE_ABSOLUTE) {
        return async_alarm_start_abs(self, start_time);
    } else {
        return async_alarm_start_rel(self, start_time);
    }
}

ticks_t async_alarm_hal_callback(async_alarm_t *alarm) {
    if (alarm == NULL) {
        error(CODE_KEY_NOT_FOUND, "async_alarm_hal_callback: alarm is NULL", alarm);
        return 0;
    } else if (alarm->callback == NULL) {
        error(CODE_NULL_REF, "async_alarm_hal_callback: alarm callback is NULL", alarm);
        return 0;
    }

    ticks_t repeat = alarm->callback(alarm);
    /**
     * \repeat < 0 to reschedule the same alarm this many ticks from the time the alarm was previously scheduled to fire
     * \repeat > 0 to reschedule the same alarm this many ticks from the time this method returns
     * \repeat 0 to not reschedule the alarm
     */
    if (repeat > 0) {
        try(hal_async_alarm_set(alarm, hal_get_ticks() + repeat, TIME_MEASURE_RELATIVE));
    } else if (repeat < 0) {
        try(hal_async_alarm_set(alarm, alarm->next_run_abs - repeat, TIME_MEASURE_RELATIVE));
    } else {
        info("async_alarm: alarm%d callback returned 0, not rescheduling", alarm->id);
        // TODO: should we dispose the alarm here to free resources? 
        // or should we let the user decide when to dispose it?
    }

    return repeat;
}

void async_alarm_cancel(async_alarm_t *self) {
    hal_async_alarm_cancel(self);
}

void async_alarm_dispose(async_alarm_t *self) {
    hal_async_alarm_dispose(self);
}




/**** TIMER FUNCTIONS */
stopwatch_timer_t *stopwatch_timer_create(stopwatch_t *clock, char *name, time_base_t duration, time_prec_t prec, bool auto_start) {
    stopwatch_timer_t *self = (stopwatch_timer_t*)mem->alloc(sizeof(stopwatch_timer_t));
    return stopwatch_timer_init(self, clock, name, duration, prec, auto_start);
}

stopwatch_timer_t *stopwatch_timer_init(stopwatch_timer_t *self, stopwatch_t *clock, char *name, time_base_t duration, time_prec_t prec, bool auto_start) {
    self->name = name;
    self->clock = clock;
    self->duration.start = 0;
    self->duration.length = time_convert(duration, prec, TIME_PREC_TICKS); // TODO: this should be converted to ticks, wtf
    // self->duration.length = time_convert(duration, prec, TIME_PREC_TICKS);
    self->is_running = false;
    
    if (auto_start) {
        stopwatch_timer_start(self);
    } 
    return self;
}

void stopwatch_timer_start(stopwatch_timer_t *self) {
    if (!self->is_running) {
        stopwatch_timer_reset(self);
        self->is_running = true;
    } else {
        raise_error_msg("stopwatch_timer already started");
    }
}

void stopwatch_timer_stop(stopwatch_timer_t *self) {
    self->duration.start = 0;
    self->is_running = false;
}

void stopwatch_timer_reset(stopwatch_timer_t *self) {
    self->duration.start = self->clock->ticks;
}

bool stopwatch_timer_has_elapsed(stopwatch_timer_t *self) {
    stopwatch_update(self->clock); // TODO: should this happen here to guarantee we don't get stuck in a while loop outside of main?
    return stopwatch_ticks_elapsed(self->clock, self->duration.start) > self->duration.length;
}

ticks_t stopwatch_timer_remaining(stopwatch_timer_t *self) {
    return stopwatch_ticks_elapsed(self->clock, self->duration.start) - self->duration.length;
}


//**** COUNTER FUNCTIONS ****//
counter_t *stopwatch_create_counter(stopwatch_t *self) {
    counter_t *counter = (counter_t*)mem->alloc(sizeof(counter_t));
    counter->clock = self;
    counter_reset(counter);
    return counter;
}

void counter_end(counter_t *self) {
    self->end = stopwatch_now(self->clock);
}

void counter_reset(counter_t *self) {
    self->count = 0;
    self->start = stopwatch_now(self->clock);
    self->end = 0;
}

float counter_per_second(counter_t *self) {
    if (self->count == 0 || self->start == 0) {
        return 0;
    }
    
    if (self->end > 0) {
        return (float)self->count / (stopwatch_convert_to(self->clock, self->end, TIME_PREC_S) -
            stopwatch_convert_to(self->clock, self->start, TIME_PREC_S));
    } else {
        return (float)self->count / (stopwatch_convert_to(self->clock, 
            stopwatch_now(self->clock) - self->start, TIME_PREC_S));
    }
}



//**** TIMED_FUNC ****//
#if OS_CAPS(CORE_TIMED_FUNCS)

#include "t3/containers/sortlist.h"


#define __POSTPONE_SCORE 0xfffffff0
static component_log_t *__timed_funcs_log;
#define __verbose(_msg, ...) component_verbose(__timed_funcs_log, __FILE__ "::" LINE_NUM_STR "[" STR(__ASSERT_FUNC) "]: " _msg OPT_VARGS(__VA_ARGS__))
#define __debug(...) component_debug(__timed_funcs_log, __VA_ARGS__)
#define __info(...) component_info(__timed_funcs_log, __VA_ARGS__)
#define __warn(...) component_warn(__timed_funcs_log, __VA_ARGS__)
#define __error(_code, ...) component_error(__timed_funcs_log, _code, __VA_ARGS__)
#define __fatal(_code, ...) component_fatal(__timed_funcs_log, _code, __VA_ARGS__)


WEAK id32_t timed_func_register(timed_func_t *self) {
    error(CODE_UNIMPLEMENTED, "timed_func_register: not implemented");
    return ID32_INVALID;
}

WEAK id32_t timed_func_reregister(id32_t id, timed_func_t *self) {
    error(CODE_UNIMPLEMENTED, "timed_func_reregister: not implemented");
    return ID32_INVALID;
}

WEAK code_t timed_func_stop(id32_t func_id) {
    error(CODE_UNIMPLEMENTED, "timed_func_stop: not implemented");
}

void timed_func_reset(timed_func_t *self) {
    self->id = ID32_INVALID;
    self->trigger_type = TIMED_TRIGGER_NONE;
    self->trigger.ticks = 0;
    self->callback = NULL;
    self->state = NULL;
    self->repeat_type = TIMED_REPEAT_NONE;
    self->repeat.ticks = 0;
    self->priority = PRIORITY_MIN;
}

code_t timed_func_init(timed_func_t *self, timed_trigger_type_t trigger_type, timed_args_t trigger_arg, 
    timed_repeat_type_t repeat_type, timed_args_t repeat_args, void (*callback)(timed_func_t *timer), void *state) {
    timed_func_reset(self);
    self->state = state;
    self->callback = callback;
    self->trigger_type = trigger_type;
    self->repeat_type = repeat_type;
    self->repeat = repeat_args;
    self->trigger = trigger_arg;

    return CODE_SUCCESS;
}

// code_t timed_func_init(timed_func_t *self, ticks_t target_ticks, time_measure_t target_measure, 
//     ticks_t repeat, void (*func)(timed_func_t *timer), void *state) {
//     if (target_measure == TIME_MEASURE_ABSOLUTE) {
//         self->target_ticks = target_ticks;
//     } else if (target_measure == TIME_MEASURE_RELATIVE) {
//         self->target_ticks = hal_get_ticks() + target_ticks;
//     } else {
//         return error(CODE_INVALID_PARAM, "timed_func_init: invalid target_measure");
//     }

//     self->id = ID32_INVALID;
//     self->repeat = repeat;
//     self->func = func;
//     self->state = state;
//     self->next = NULL;
//     self->trigger = {0};

//     return CODE_SUCCESS;
// }


WEAK bool timed_func_is_ready(timed_func_t *timer) {
    if (timer == NULL) {
        __error(CODE_NULL_REF, "timed_func_is_ready: timer is NULL");
        return false;
    }
    if (timer->trigger_type == TIMED_TRIGGER_PREDICATE) {
        return timer->trigger.predicate(timer);
    } else if (timer->trigger_type == TIMED_TRIGGER_DELAY) {
        // TIMED_TRIGGER_DELAY should calculate the abs_frame when it is registered and change it's trigger type
        __error(CODE_INVALID_STATE, "timed_func_is_ready: relative time trigger should not reach here");
    } else if (timer->trigger_type == TIMED_TRIGGER_REL_FRAME) {
        // TIMED_TRIGGER_REL_FRAME should calculate the abs_frame when it is registered and change it's trigger type
        __error(CODE_INVALID_STATE, "timed_func_is_ready: relative frame trigger should not reach here");
    } else if (timer->trigger_type == TIMED_TRIGGER_ABS_FRAME) {
        return timer->trigger.frame <= get_frame();
    } else if (timer->trigger_type == TIMED_TRIGGER_PULSE) {
        return *((byte_t *)timer->trigger.pulse_addr) > 0;
    } else if (timer->trigger_type == TIMED_TRIGGER_TIME) {
        return get_ticks() >= timer->trigger.ticks;
    } else {
        __error(CODE_INVALID_STATE, "timed_func_calc_score: invalid trigger type %u", timer->trigger_type);
        return false;
    }
}

uint32_t timed_func_calc_score(timed_func_t *timer) {
    if (timer->trigger_type == TIMED_TRIGGER_PREDICATE) {
        bool rdy = timer->trigger.predicate(timer);
        if (rdy) {
            return timer->priority;
        } else {
            return __POSTPONE_SCORE;
        }
    } else if (timer->trigger_type == TIMED_TRIGGER_DELAY) {
        return timer->trigger.ticks + timer->priority;
    } else if (timer->trigger_type == TIMED_TRIGGER_REL_FRAME) {
        // TIMED_TRIGGER_REL_FRAME should calculate the abs_frame when it is registered and change it's trigger type
        __error(CODE_INVALID_STATE, "timed_func_calc_score: relative frame trigger should not reach here");
    } else if (timer->trigger_type == TIMED_TRIGGER_ABS_FRAME) {
        long diff = timer->trigger.frame - get_frame();
        if (diff > 0) {
            return diff + timer->priority;
        } else {
            // if diff is negative, compensate for the timer's priority, or cancel it out completely
            if (-diff > timer->priority) {
                return 0;
            } else {
                return timer->priority + diff;
            }
        }
    } else if (timer->trigger_type == TIMED_TRIGGER_PULSE) {
        bool pulse_active = *((byte_t *)timer->trigger.pulse_addr);
        if (pulse_active) {
            return timer->priority;
        } else {
            return __POSTPONE_SCORE;
        }
    } else if (timer->trigger_type == TIMED_TRIGGER_TIME) {
        long diff = timer->trigger.ticks - get_ticks();
        if (diff > 0) {
            return diff + timer->priority;
        } else {
            // if diff is negative, compensate for the timer's priority, or cancel it out completely
            if (-diff > timer->priority) {
                return 0;
            } else {
                return timer->priority + diff;
            }
        }
    } else {
        __error(CODE_INVALID_STATE, "timed_func_calc_score: invalid trigger type %u", timer->trigger_type);
        return 0;
    }
}

WEAK int timed_func_compare(datatype_comparison_t *compare) {
    timed_func_t *func_a = compare->a;
    timed_func_t *func_b = compare->b;

    uint32_t a_score = timed_func_calc_score(func_a);
    uint32_t b_score = timed_func_calc_score(func_b);

    return a_score - b_score;
}

extern code_t time_funcs_set_log(component_log_t *log) {
    if (log == NULL) {
        return error(CODE_NULL_REF, "time_funcs_set_log: log is NULL");
    }
    if (__timed_funcs_log != NULL) {
        warn("time_funcs_set_log: log is already set, overwriting");
    }
    __timed_funcs_log = log;
    return CODE_SUCCESS;
}


#endif

#endif

