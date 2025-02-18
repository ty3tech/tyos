#pragma once

#include "t3/core.h"
#include "t3/math.h"
#include "t3/core/time.h"
#include "t3/shared/fft.h"
#if STFT_ENABLED
#include "t3/lib/spectrum/trans.h"
#endif
#ifdef FFT_IMPL_KISSFFT
#include "t3/lib/kiss_fft.h"
#include "t3/lib/kiss_fftr.h"
#else
#include "t3/lib/pocketfft.h"
#endif


#if OS_CAPS(AUDIO_SPECTRUM)


#define MAIN_FREQ_COUNT 4
#define DYNAMIC_RANGE 400
#define ACTIVE_THRESHOLD_FACTOR 3.5
#define IDLE_THRESHOLD_FACTOR 1.5
#define POWER_MODIFIER 1.0
#define MIN_VALID_FREQ 40
#define MAX_VALID_FREQ 5000
#define SPECTRUM_BUF_SIZE STFT_FRAME_SIZE

typedef float spectral_val_t;

typedef struct {
    int32_t index;
    spectral_val_t freq;
    spectral_val_t abs_pwr;
    spectral_val_t rel_pwr;
} spectral_freq_t;

typedef enum {
    SPECTRUM_STATE_UNINITIALIZED,
    SPECTRUM_STATE_IDLE,
    SPECTRUM_STATE_CAPTURING,
    SPECTRUM_STATE_ANALYZING,
    SPECTRUM_STATE_DISPOSED
} spectrum_state_t;


typedef struct {
#ifdef FFT_IMPL_KISSFFT
    kiss_fftr_cfg cfg;
#else
    rfft_plan fft_plan;
#endif
#if STFT_ENABLED
    struct trans *stft;
    fft_input_t frame[STFT_FRAME_SIZE];
    float fft_freqs[FFT_WINDOW_SIZE];
#else
    float fft_freqs[FFT_SAMPLE_SIZE];
#endif
    fft_input_t samples[FFT_SAMPLE_SIZE];
    fft_output_t output[FFT_SAMPLE_SIZE];
    ticks_t start;
    spectrum_state_t state;
    float amplitude;
    bool auto_compute;
    uint32_t N;
    float sample_rate;
    float freq_res;
    len_t compute_cnt;
    spectral_freq_t main_freqs[MAIN_FREQ_COUNT];
    spectral_freq_t avg_freqs[MAIN_FREQ_COUNT];
    spectral_freq_t totals[MAIN_FREQ_COUNT];
    float avg_freq;
    float total_power;
    float idle_threshold;
    float active_threshold;
    float dynamic_range;
    bool is_idle;
    bool adjust_analysis;
#if OS_CAPS(CORE_PROPS)
    prop_t idle_thresh_prop;
    prop_t active_thresh_prop;
    prop_t dyn_range_prop;
#endif
} spectrum_analyzer_t;

spectrum_analyzer_t *spectrum_create(uint32_t sample_rate, float amplitude, float idle_threshold, bool auto_compute);
code_t spectrum_init(spectrum_analyzer_t *self, uint32_t sample_rate, float amplitude, float idle_threshold, bool auto_compute);
float spectrum_get_dynamic(spectrum_analyzer_t *self, float freq, float abs_pwr);
void spectrum_compute(spectrum_analyzer_t *self);
code_t spectrum_begin_capture(spectrum_analyzer_t *self);
void spectrum_capture_sample(spectrum_analyzer_t *self, float v);

#endif