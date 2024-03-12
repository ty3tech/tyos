#include "t3/time.h"


/**** GENERAL FUNCTIONS */
float ns_to_s(float ns) {
    return ns / TIME_PRECISION_NS;
}

float us_to_s(float us) {
    return us / TIME_PRECISION_US;
}

float ms_to_s(float ms) {
    return ms / TIME_PRECISION_MS;
}

float s_to_ns(float s) {
    return s * TIME_PRECISION_NS;
}

float s_to_us(float s) {
    return s * TIME_PRECISION_US;
}

float s_to_ms(float s) {
    return s * TIME_PRECISION_MS;
}

float convert_time(float time, time_precisions_t from, time_precisions_t to) {
    if (from == to) {
        return time;
    } else {
        return time * ((float)to / from);
    }
}

float ticks_to_s(ticks_t ticks) {
    convert_time(ticks, TICKS_PREC, TIME_PRECISION_S);
}

ticks_t get_ticks() {
    return time_us_64();
    // return get_absolute_time()._private_us_since_boot;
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

stopwatch_t *stopwatch_create(time_precisions_t precision) {
    stopwatch_t *self = talloc(sizeof(stopwatch_t));
    self->precision = precision;

    stopwatch_reset(self);

    return self;
}

void stopwatch_start(stopwatch_t *self) {
    self->stop = 0;
    self->start = get_ticks();
    self->is_running = true;
}

void stopwatch_stop(stopwatch_t *self) {
    self->is_running = false;
    self->stop = get_ticks();
}

void stopwatch_pause(stopwatch_t *self, bool is_paused) {
    self->is_running = is_paused;
}

static prec_time_t __get_elapsed(stopwatch_t *self, ticks_t since) {
    return ticks_to_s(since);
}

void stopwatch_update(stopwatch_t *self) {
    if (self->start > 0) {
        self->last_frame = self->ticks;
        if (self->is_running) {
            self->ticks = get_ticks();
            self->elapsed = __get_elapsed(self, self->last_frame);
            self->total_elapsed = __get_elapsed(self, self->start);
            self->total_frames++;
        }
    }
}


/**** TIMER FUNCTIONS */
stopwatch_timer_t *stopwatch_create_timer(stopwatch_t *self, prec_time_t duration, bool auto_start) {
    stopwatch_timer_t *timer = talloc(sizeof(stopwatch_timer_t));
    timer->clock = self;
    timer->duration = duration;
    if (auto_start) {
        timer->start = self->total_elapsed;
    } else {
        timer->start = 0;
    }
    return timer;
}

bool stopwatch_timer_is_running(stopwatch_timer_t *self) {
    return self->start > 0;
}

void stopwatch_timer_start(stopwatch_timer_t *self) {
    if (!stopwatch_timer_is_running(self)) {
        self->start = self->clock->total_elapsed;
    }
}

void stopwatch_timer_stop(stopwatch_timer_t *self) {
    self->start = 0;
}

void stopwatch_timer_reset(stopwatch_timer_t *self) {
    self->start = self->clock->total_elapsed;
}

