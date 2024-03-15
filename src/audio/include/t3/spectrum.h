#pragma once

#include "t3/core.h"
#include "t3/math.h"
#include "t3/lib/kiss_fft.h"
#include "t3/lib/kiss_fftr.h"
#include "t3/lib/pocketfft.h"
#include "t3/lib/spectrum/trans.h"

#define FFT_PRECISION_DOUBLE
#define FFT_IMPL_KISSFFT

#define SAMPLE_SIZE 512
#define MAIN_FREQ_COUNT 4
#define IDLE_THRESHOLD_FACTOR 25
#define MIN_VALID_FREQ 40
#define MAX_VALID_FREQ 5000


#ifdef FFT_IMPL_KISSFFT
typedef float fft_real_t;
#else
typedef double fft_real_t;
#endif

#ifdef FFT_IMPL_KISSFFT
typedef kiss_fft_cpx fft_complex_t;
#elif defined(FFT_IMPL_POCKETFFT)
typedef complex fft_real_t fft_complex_t;
#endif


typedef struct {
    int index;
    float freq;
    float abs_pwr;
    float rel_pwr;
} spectral_freq_t;


typedef struct {
#ifdef FFT_IMPL_KISSFFT
    kiss_fftr_cfg cfg;
    fft_complex_t output[SAMPLE_SIZE];
#else
    fft_real_t *output;
    rfft_plan fft_plan;
    struct trans *stft;
#endif
    double start;
    float amplitude;
    bool auto_compute;
    uint32_t N;
    float fft_freqs[SAMPLE_SIZE];
    fft_real_t samples[SAMPLE_SIZE];
    float sample_rate;
    float freq_res;
    uint compute_cnt;
    spectral_freq_t main_freqs[MAIN_FREQ_COUNT];
    spectral_freq_t avg_freqs[MAIN_FREQ_COUNT];
    spectral_freq_t totals[MAIN_FREQ_COUNT];
    float idle_threshold;
    bool is_idle;
    bool adjust_analysis;
} spectrum_analyzer_t;

spectrum_analyzer_t *spectrum_create(uint32_t sample_rate, float amplitude, float idle_threshold, bool auto_compute);
void spectrum_compute(spectrum_analyzer_t *self);
void spectrum_capture_sample(spectrum_analyzer_t *self, float v);