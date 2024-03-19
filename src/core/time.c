#include "t3/time.h"
#include "t3/log.h"


/**** TIME FUNCTIONS */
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

ticks_t get_ticks() {
    return time_us_64();
    // return get_absolute_time()._private_us_since_boot;
}

time_base_t time_elapsed(time_base_t start, time_base_t end, time_prec_t from, time_prec_t to) {
    return time_convert(end - start, from, to);
}

time_base_t time_convert(time_base_t time, time_prec_t from, time_prec_t to) {
    if ((uint64_t)from == (uint64_t)to) {
        return time;
    } else {
        return time * ((time_base_t)to / (time_prec_t)from);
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

ptime_t ptime_convert(ptime_t *from, ptime_t *to) {
    if (from->prec == to->prec) {
        to->base = from->base;
    } else {
        to->base = time_convert(from->base, from->prec, to->prec);
    }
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



//**** TIMESPAN FUNCTIONS ****//
timespan_t *timespan_create(time_base_t start, time_base_t length, time_prec_t prec) {
    timespan_t *self = (timespan_t*)talloc(sizeof(timespan_t));
    self->start = start != 0 ? (ticks_t)time_convert(start, prec, TICKS_PREC) : 0;
    self->length = (ticks_t)time_convert(length, prec, TICKS_PREC);
    return self;
}

ticks_t timespan_end(timespan_t *self) {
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
    stopwatch_t *self = (stopwatch_t*)talloc(sizeof(stopwatch_t));
    return stopwatch_init(self, prec, auto_start);
}

stopwatch_t *stopwatch_init(stopwatch_t *self, time_prec_t prec, bool auto_start) {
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

ticks_t stopwatch_ticks_elapsed(stopwatch_t *self, ticks_t since) {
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
    if (self->start > 0) {
        self->last_frame = self->ticks;
        if (self->is_running) {
            self->ticks = get_ticks();
            self->elapsed = stopwatch_convert_from(self, stopwatch_ticks_elapsed(self, self->last_frame), TICKS_PREC);
            self->total_elapsed = stopwatch_convert_from(self, stopwatch_ticks_elapsed(self, self->start), TICKS_PREC);
            self->total_frames++;
            // debug("frame[%i] ticks=%i, elapsed=%f, total=%f", self->total_frames, self->ticks, self->elapsed, self->total_elapsed);
        }
    }
}

time_base_t stopwatch_now(stopwatch_t *self) {
    // TODO: calc this on demand?
    return self->total_elapsed;
    // return time_convert(self->ticks, TICKS_PREC, self->prec);
}


/**** TIMER FUNCTIONS */
stopwatch_timer_t *stopwatch_timer_create(stopwatch_t *clock, char *name, time_base_t duration, time_prec_t prec, bool auto_start) {
    stopwatch_timer_t *self = (stopwatch_timer_t*)talloc(sizeof(stopwatch_timer_t));
    return stopwatch_timer_init(self, clock, name, duration, prec, auto_start);
}

stopwatch_timer_t *stopwatch_timer_init(stopwatch_timer_t *self, stopwatch_t *clock, char *name, time_base_t duration, time_prec_t prec, bool auto_start) {
    self->name = name;
    self->clock = clock;
    self->duration.start = 0;
    self->duration.length = duration;
    // self->duration = timespan_create(0, duration, prec);
    self->is_running = false;
    debug("timer[%s] created, len=%i, auto_start=%i", self->name, self->duration.length, auto_start ? 1 : 0);
    
    if (auto_start) {
        debug("timer[%s] auto-starting", self->name);
        stopwatch_timer_start(self);
    } 
    return self;
}

void stopwatch_timer_start(stopwatch_timer_t *self) {
    if (!self->is_running) {
        stopwatch_timer_reset(self);
        self->is_running = true;
        debug("timer[%s] started, start=%i, len=%i, finish=%i", self->name, self->duration.start, self->duration.length, timespan_end(&self->duration));
    } else {
        raise_error_msg("stopwatch_timer already started");
    }
}

void stopwatch_timer_stop(stopwatch_timer_t *self) {
    self->duration.start = 0;
    self->is_running = false;
    debug("timer[%s] stopped at %i", self->name, get_ticks());
}

void stopwatch_timer_reset(stopwatch_timer_t *self) {
    // self->duration.start = stopwatch_convert_to(self->clock, stopwatch_now(self->clock), self->duration.prec);
    self->duration.start = self->clock->ticks;
    debug("timer[%s] reset, start=%i, len=%i, finish=%i", self->name, self->duration.start, self->duration.length, timespan_end(&self->duration));
}

bool stopwatch_timer_has_elapsed(stopwatch_timer_t *self) {
    return stopwatch_ticks_elapsed(self->clock, self->duration.start) > self->duration.length;
    // return stopwatch_now(self->clock) > stopwatch_convert_from(self->clock, timespan_end(&self->duration), self->duration.prec);
}

ticks_t stopwatch_timer_remaining(stopwatch_timer_t *self) {
    return stopwatch_ticks_elapsed(self->clock, self->duration.start) - self->duration.length;

    // // time_base_t end = stopwatch_convert_from(self->clock, timespan_end(&self->duration),  self->duration.prec);
    // time_base_t end = timespan_end(&self->duration);
    // time_base_t now = stopwatch_convert_now(self->clock, self->duration.prec);
    // // time_base_t s_remain = time_convert(end - now, self->clock->prec, TIME_PREC_S);
    // time_base_t remain = end - now;
    // time_base_t remain_s = time_convert(end - now, self->duration.prec, TIME_PREC_S);

    // if (remain > 0) {
    //     debug("%f seconds remaining", remain);
    // } else {
    //     debug("timer elapsed %f seconds ago", remain);
    // }

    // return remain;
}


//**** COUNTER FUNCTIONS ****//
counter_t *stopwatch_create_counter(stopwatch_t *self) {
    counter_t *counter = (counter_t*)talloc(sizeof(counter_t));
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
