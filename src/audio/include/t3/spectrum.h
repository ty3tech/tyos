#pragma once

#include "t3/core.h"
#include "t3/math.h"
#include "t3/lib/kiss_fft.h"
#include "t3/lib/kiss_fftr.h"


#define SAMPLE_SIZE 3000
#define MAIN_FREQ_COUNT 4

typedef struct {
    float freq;
    float abs_pwr;
    float rel_pwr;
} spectral_freq_t;


typedef struct {
    double start;
    bool auto_compute;
    uint32_t N;
    kiss_fftr_cfg cfg;
    float fft_freqs[SAMPLE_SIZE];
    kiss_fft_scalar samples[SAMPLE_SIZE];
    kiss_fft_cpx output[SAMPLE_SIZE];
    float sample_rate;
    float freq_res;
    spectral_freq_t main_freqs[MAIN_FREQ_COUNT];
} spectrum_t;

spectrum_t *spectrum_create(uint32_t sample_rate, bool auto_compute);
void spectrum_compute(spectrum_t *self);
void spectrum_capture_sample(spectrum_t *self, float v);
void spectrum_reset(spectrum_t *self);