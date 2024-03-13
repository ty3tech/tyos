#include "t3/peak_detect.h"
#include <math.h>

#define PEAK_DETECT_DEBUG 1

#define CENTER .5f
#define THRESH_IDLE .03f
#define THRESH_LOW (CENTER - THRESH_IDLE)
// #define THRESH_LOW .45f
#define THRESH_HIGH (CENTER + THRESH_IDLE)
// #define THRESH_HIGH .55f

void peak_detect_reset(peak_detector_t *self) {
    self->first_peak = 0;
    self->first_valley = 0;
    self->count = 0;
    self->idle_count = 0;
    self->cur = CENTER;
    self->max = CENTER;
    self->max_time = 0;
    self->min = CENTER;
    self->min_time = 0;
    self->start = stopwatch_now(self->clock);
    self->last_high_time = self->start;
    self->last_low_time = self->start;
    self->dir = 0;

    counter_reset(self->samples);

    avg_reset(&self->avg_freq);
    avg_reset(&self->avg_peak);
    avg_reset(&self->avg_valley);
}

peak_detector_t *peak_detect_start(input_adc_t *input, stopwatch_t *clock, bool init_measure) {
    peak_detector_t *self = talloc(sizeof(peak_detector_t));
    self->input = input;
    self->clock = clock;
    self->samples = stopwatch_create_counter(clock);
    self->reset_timer = NULL;
    peak_detect_reset(self);

    if (init_measure) {
        peak_detect_update(self);
    }

    return self;
}

static bool __is_valid_peak(peak_detector_t *self) {
    return self->first_peak == 0 || in_rangef(self->cur, self->first_peak,
         .1 + (.1 / (self->count > 1 ? self->count / 2 : 1)), // below peak
         .05 + (.8 / (self->count > 1 ? self->count / 2 : 1))); // above peak
}

static bool __is_valid_valley(peak_detector_t *self) {
    return self->first_valley == 0 || in_rangef(self->cur, self->first_valley, 
    .05 + (.8 / (self->count > 1 ? self->count / 2 : 1)), // below valley
    .1 + (.1 / (self->count > 1 ? self->count / 2 : 1))); // above valley
}

void peak_detect_update(peak_detector_t *self) {
    self->cur = self->input->get_value(self->input);
    self->samples->count++;
    
//**** CHECK FOR IDLE OR DETECT START ****//
    if (self->cur > CENTER - THRESH_IDLE && self->cur < CENTER + THRESH_IDLE) {
        self->idle_count++;
    } else {
        self->idle_count = 0;

        if (self->dir == 0) {
            if (self->cur > THRESH_HIGH) {
                self->dir = 1;
            } else if (self->cur < THRESH_LOW) {
                self->dir = -1;
            } else {
                // outside of idle but not crossing any threshold? should this be a scenario?
                return;
            }
        }


//**** CHECK FOR TRANSITION FROM HIGH->LOW / LOW->HIGH ****//
        if (self->dir == 1 && self->cur < THRESH_LOW) {
            // transition from high to low, track current high peak
            if (self->max_time > 0) {
                self->first_peak = self->max;
#if PEAK_DETECT_DEBUG
                // printf("[%i] first_peak set to: %f\n", self->count, self->first_peak);
#endif
                self->last_freq_high = time_to_freq(self->max_time - self->last_high_time, self->clock->prec, FREQ_PREC_HZ);
                self->last_freq = self->last_freq_high + self->last_freq_low;
                // self->count++;
                avg_add(&self->avg_freq, 1, self->last_freq);
                avg_add(&self->avg_peak, 1, self->first_peak);
#if PEAK_DETECT_DEBUG
                // printf("TRANS[%i]: HIGH[%0.2f] -> LOW[%0.2f], AVG: %s\n", self->count, self->max, self->cur, avg_print(&self->avg_valley));
#endif
                // printf("    CUR: %0.2f, DIR: %i, COUNT: %i, TOT: %0.2f, AVG: %0.2f\n", self->cur, self->dir, self->count, self->total, self->avg_freq);
                // printf("    MIN(v/t): %0.2f / %0.2f, MAX(v/t): %0.2f / %0.2f\n", self->min, self->min_time, self->max, self->max_time);
                // printf("    HIGH(f/t): %0.2f / %0.2f, LOW(f/t): %0.2f / %0.2f\n", self->last_freq_high, self->last_high_time, self->last_freq_low, self->last_low_time);

                self->last_high_time = self->max_time;
                self->max = CENTER;
                self->max_time = 0;
            } else {
#if PEAK_DETECT_DEBUG
                printf("!![%i] TRANS: HIGH[%0.2f] -> LOW[%0.2f], ERROR: missed a high peak\n", self->count, self->max, self->cur);
#endif
            }
            self->dir = -1;
        } else if (self->dir == -1 && self->cur > THRESH_HIGH) {
            // transition from low to high, track current low peak
            if (self->min_time > 0) {
                self->first_valley = self->min;
#if PEAK_DETECT_DEBUG
                // printf("[%i] first_valley set to: %f\n", self->count, self->first_valley);
#endif
                self->last_freq_low = time_to_freq(self->min_time - self->last_low_time, self->clock->prec, FREQ_PREC_HZ);
                self->count++;
                avg_add(&self->avg_freq, 1, self->last_freq);
                avg_add(&self->avg_valley, 1, self->first_valley);
#if PEAK_DETECT_DEBUG
                // printf("TRANS[%i]: LOW[%0.2f] -> HIGH[%0.2f], AVG: %s\n", self->count, self->min, self->cur, avg_print(&self->avg_valley));
#endif
                // printf("TRANS[%i]: LOW[%0.2f] -> HIGH[%0.2f], FREQ: %f\n", self->count, self->min, self->cur, self->last_freq_low + self->last_freq_high);
                // printf("    CUR: %0.2f, DIR: %i, COUNT: %i, TOT: %0.2f, AVG: %0.2f\n", self->cur, self->dir, self->count, self->total, self->avg_freq);
                // printf("    MIN(v/t): %0.2f / %0.2f, MAX(v/t): %0.2f / %0.2f\n", self->min, self->min_time, self->max, self->max_time);
                // printf("    HIGH(f/t): %0.2f / %0.2f, LOW(f/t): %0.2f / %0.2f\n", self->last_freq_high, self->last_high_time, self->last_freq_low, self->last_low_time);

                self->last_low_time = self->min_time;
                self->min = CENTER;
                self->min_time = 0;
            } else {
#if PEAK_DETECT_DEBUG
                printf("!![%i] TRANS: LOW[%0.2f] -> HIGH[%0.2f], ERROR: missed low peak\n", self->count, self->min, self->cur);
#endif
            }
            self->dir = 1;
        }


//**** CHECK CURRENT VALUE FOR NEW PEAKS/VALEYS ****//
        if (self->dir == 1 && self->cur > self->max) {
            if (__is_valid_peak(self)) {
                // self->first_peak = self->cur;
                self->max = self->cur;
                self->max_time = stopwatch_now(self->clock);
                // printf("detected new MAX: %0.2f @ %0.2f\n", self->max, self->max_time);
            } else if (self->cur > self->first_peak) {
                // indicates a new note has started
#if PEAK_DETECT_DEBUG
                printf("!![%i] new peak detected: %f > %f\n", self->count, self->cur, self->first_peak);
#endif
            } else {
                // assume any peak significantly smaller is a harmonic or something else, not the fundamental
#if PEAK_DETECT_DEBUG
                printf("!![%i] false peak detected: %f < %f\n", self->count, self->cur, self->first_peak);
#endif
            }
            // printf("detected new MAX: %0.2f @ %0.2f\n", self->max, self->max_time);
        } else if (self->dir == -1 && self->cur < self->min) {
            if (__is_valid_valley(self)) {
                // self->first_valley = self->cur;
                self->min = self->cur;
                self->min_time = stopwatch_now(self->clock);
            } else if (self->cur < self->first_valley) {
#if PEAK_DETECT_DEBUG
                printf("!![%i] new valley detected: %f < %f\n", self->count, self->cur, self->first_valley);
#endif
            } else {
#if PEAK_DETECT_DEBUG
                printf("!![%i] false valley detected: %f > %f\n", self->count, self->cur, self->first_valley);
#endif
            }
            // printf("detected new MIN: %0.2f @ %0.2f\n", self->min, self->min_time);
        }
    }
}

bool peak_detect_is_valid(peak_detector_t *self) {
    return !isnanf(self->max) && !isnanf(self->max_time);
}