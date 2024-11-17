
#pragma once

#include "t3/core.h"
#include "t3/io/pins.h"
#include "t3/io/adc.h"
#include "t3/math.h"
#include "t3/core/time.h"

#if OS_CAPS(IO_PEAK_DETECT)

// typedef float magnitude_t;
typedef float peak_prec_t;

typedef struct {
    input_adc_t *input;
    time_base_t start;
    stopwatch_t *clock;
    counter_t *samples;
    stopwatch_timer_t *reset_timer;
    int dir;
    uint32_t count;
    uint32_t idle_count;
    avg_t avg_freq;
    peak_prec_t cur;
    peak_prec_t max;
    time_base_t max_time;
    peak_prec_t min;
    time_base_t min_time;
    time_base_t last_high_time;
    freq_base_t last_freq_high;
    time_base_t last_low_time;
    freq_base_t last_freq_low;
    freq_base_t last_freq;
    peak_prec_t first_peak;
    avg_t avg_peak;
    peak_prec_t first_valley;
    avg_t avg_valley;
    uint32_t last_capture;
} peak_detector_t;

#if HAL_CAPS(TIME)
#if HAL_CAPS(ADC)
void peak_detect_reset(peak_detector_t *self);
peak_detector_t *peak_detect_start(input_adc_t *input, stopwatch_t *clock, bool init_measure);
void peak_detect_update(peak_detector_t *self);
bool peak_detect_is_valid(peak_detector_t *self);
#endif

#endif
#endif