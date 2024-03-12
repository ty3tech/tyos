#pragma once

#include "t3/core.h"
#include "t3/math.h"
#include "t3/lib/kiss_fft.h"
#include "t3/lib/kiss_fftr.h"


#define SAMPLE_SIZE 1500
#define MAIN_FREQ_COUNT 4
#define IDLE_THRESHOLD_FACTOR 2000
#define MIN_VALID_FREQ 70
#define MAX_VALID_FREQ 5000

typedef struct {
    int index;
    float freq;
    float abs_pwr;
    float rel_pwr;
} spectral_freq_t;


typedef struct {
    double start;
    float amplitude;
    bool auto_compute;
    uint32_t N;
    kiss_fftr_cfg cfg;
    float fft_freqs[SAMPLE_SIZE];
    kiss_fft_scalar samples[SAMPLE_SIZE];
    kiss_fft_cpx output[SAMPLE_SIZE];
    float sample_rate;
    float freq_res;
    uint compute_cnt;
    spectral_freq_t main_freqs[MAIN_FREQ_COUNT];
    spectral_freq_t avg_freqs[MAIN_FREQ_COUNT];
    spectral_freq_t totals[MAIN_FREQ_COUNT];
    float idle_threshold;
    bool is_idle;
    bool adjust_analysis;
} spectrum_t;

spectrum_t *spectrum_create(uint32_t sample_rate, float amplitude, float idle_threshold, bool auto_compute);
void spectrum_compute(spectrum_t *self);
void spectrum_capture_sample(spectrum_t *self, float v);