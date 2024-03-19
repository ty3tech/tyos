#include "t3/time.h"
#include "t3/log.h"


/**** GENERAL FUNCTIONS */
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

time_base_t elapsed(time_base_t start, time_base_t end) {
    return end - start;
}

time_base_t convert_elapsed(time_base_t start, time_base_t end, time_prec_t from, time_prec_t to) {
    return convert_time(elapsed(start, end), from, to);
}

time_base_t convert_time(time_base_t time, time_prec_t from, time_prec_t to) {
    if ((uint64_t)from == (uint64_t)to) {
        return time;
    } else {
        return time * ((time_base_t)to / (time_prec_t)from);
    }
}

prec_time_t convert_ptime(prec_time_t time, time_prec_t to) {
    if (time.prec == to) {
        return time;
    } else {
        return (prec_time_t) { 
            .prec = time.prec, 
            .base = time.base * ((time_base_t)to / time.prec) 
        };
    }
}

time_base_t ticks_to_s(ticks_t ticks) {
    convert_time(ticks, TICKS_PREC, TIME_PREC_S);
}

ticks_t get_ticks() {
    return time_us_64();
    // return get_absolute_time()._private_us_since_boot;
}

prec_freq_t ptime_to_freq(prec_time_t time) {
    return (prec_freq_t) {
        .base = 1 / time.base,
        .prec = (freq_prec_t)time.prec
    };
}

freq_base_t time_to_freq(time_base_t time, time_prec_t time_prec, freq_prec_t freq_prec) {
    if ((uint32_t)time_prec == (uint32_t)freq_prec) {
        return 1.0f / time;
    } else {
        return (1.0f / time) * (time_prec / (time_base_t)freq_prec);
    }
}

prec_time_t pfreq_to_time(prec_freq_t freq) {
    return (prec_time_t) {
        .base = 1 / freq.base,
        .prec = (time_prec_t)freq.prec
    };
}

prec_time_t freq_to_time(freq_base_t freq, freq_prec_t prec) {
    return (prec_time_t) {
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

time_base_t timespan_end(timespan_t *self) {
    return self->start + self->length;
}


/**** STOPWATCH FUNCTIONS */
void stopwatch_reset(stopwatch_t *self) {
    self->elapsed = 0;
    self->last_frame = 0;
    self->start = 0;
    self->ticks = 0;
    self->stop = 0;
    self->total_elapsed = 0;
    self->total_frames = 0;
    self->is_running = false;
}

stopwatch_t *stopwatch_create(time_prec_t prec, bool auto_start) {
    stopwatch_t *self = talloc(sizeof(stopwatch_t));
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

time_base_t stopwatch_ticks_elapsed(stopwatch_t *self, ticks_t since) {
    return convert_time((time_base_t)(self->ticks - since), TICKS_PREC, self->prec);
}

bool stopwatch_has_elapsed(stopwatch_t *self, time_base_t time, time_prec_t prec) {
    return convert_time(time, prec, self->prec) <= self->total_elapsed;
}

time_base_t stopwatch_convert_to(stopwatch_t *self, time_base_t time, time_prec_t to) {
    return convert_time(time, self->prec, to);
}

time_base_t stopwatch_convert_from(stopwatch_t *self, time_base_t time, time_prec_t from) {
    return convert_time(time, from, self->prec);
}

time_base_t stopwatch_convert_now(stopwatch_t *self, time_prec_t to) {
    return convert_time(stopwatch_now(self), self->prec, to);
}

void stopwatch_update(stopwatch_t *self) {
    if (self->start > 0) {
        self->last_frame = self->ticks;
        if (self->is_running) {
            self->ticks = get_ticks();
            self->elapsed = stopwatch_ticks_elapsed(self, self->last_frame);
            self->total_elapsed = stopwatch_ticks_elapsed(self, self->start);
            self->total_frames++;
            // debug("frame[%i] ticks=%i, elapsed=%f, total=%f", self->total_frames, self->ticks, self->elapsed, self->total_elapsed);
        }
    }
}

time_base_t stopwatch_now(stopwatch_t *self) {
    // TODO: calc this on demand?
    return self->total_elapsed;
    // return convert_time(self->ticks, TICKS_PREC, self->prec);
}


/**** TIMER FUNCTIONS */
stopwatch_timer_t *stopwatch_create_timer(stopwatch_t *self, time_base_t duration, time_prec_t prec, bool auto_start) {
    stopwatch_timer_t *timer = talloc(sizeof(stopwatch_timer_t));
    timer->clock = self;
    timer->duration.start = 0;
    timer->duration.length = (ticks_t)(duration, prec, TICKS_PREC);
    timer->duration.prec = prec;
    timer->is_running = false;
    
    if (auto_start) {
        stopwatch_timer_start(timer);
    } 
    return timer;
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
    // self->duration.start = stopwatch_convert_to(self->clock, stopwatch_now(self->clock), self->duration.prec);
    self->duration.start = get_ticks();
}

bool stopwatch_timer_has_elapsed(stopwatch_timer_t *self) {
    return stopwatch_ticks_elapsed(self->clock, self->duration.start) > self->duration;
    // return stopwatch_now(self->clock) > stopwatch_convert_from(self->clock, timespan_end(&self->duration), self->duration.prec);
}

ticks_t stopwatch_timer_remaining(stopwatch_timer_t *self) {
    return stopwatch_ticks_elapsed(self->clock, self->duration.start) - self->duration;

    // time_base_t end = stopwatch_convert_from(self->clock, timespan_end(&self->duration),  self->duration.prec);
    time_base_t end = timespan_end(&self->duration);
    time_base_t now = stopwatch_convert_now(self->clock, self->duration.prec);
    // time_base_t s_remain = convert_time(end - now, self->clock->prec, TIME_PREC_S);
    time_base_t remain = end - now;
    time_base_t remain_s = convert_time(end - now, self->duration.prec, TIME_PREC_S);

    if (remain > 0) {
        debug("%f seconds remaining", remain);
    } else {
        debug("timer elapsed %f seconds ago", remain);
    }

    return remain;
}


//**** COUNTER FUNCTIONS ****//
counter_t *stopwatch_create_counter(stopwatch_t *self) {
    counter_t *counter = talloc(sizeof(counter_t));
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
