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


#define SPECTRUM_MAIN_FREQ_COUNT 4
#define SPECTRUM_SAMPLE_RATE_DEFAULT 10000
#define SPECTRUM_AMPLITUDE_DEFAULT 1.0f
#define SPECTRUM_DYNAMIC_RANGE_FACTOR_DEFAULT 400
#define SPECTRUM_ACTIVE_THRESHOLD_FACTOR_DEFAULT 3.5
#define SPECTRUM_IDLE_THRESHOLD_FACTOR_DEFAULT 1.5
#define SPECTRUM_POWER_MODIFIER_DEFAULT 1.0
#define SPECTRUM_MIN_VALID_FREQ_DEFAULT 40
#define SPECTRUM_MAX_VALID_FREQ_DEFAULT 5000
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
    spectral_freq_t main_freqs[SPECTRUM_MAIN_FREQ_COUNT];
    spectral_freq_t avg_freqs[SPECTRUM_MAIN_FREQ_COUNT];
    spectral_freq_t totals[SPECTRUM_MAIN_FREQ_COUNT];
    float avg_freq;
    float total_power;
    // idle_threshold = (amplitude * idle_threshold_factor) * power_modifier
    float idle_threshold;
    // active_threshold = (amplitude * active_threshold_factor) * power_modifier
    float active_threshold;
    // dynamic_range = (amplitude * dynamic_range) * power_modifier
    float dynamic_range;
    // true if the no valid tone is currently detected
    bool is_idle;
    // if true, spectrum will re-compute continuous samples adjusting values based on previous results
    // if false, spectrum will compute each sample independently
    // setting this true can lead to smoother results, but can also lead to false positives and 
    // errors when rapidly changing tones
    // it true, tone changes will be sharp and abrupt but more responsive and accurate
    bool adjust_analysis;
    spectral_val_t min_freq;
    spectral_val_t max_freq;
#if OS_CAPS(CORE_PROPS)
    prop_t idle_thresh_prop;
    prop_t active_thresh_prop;
    prop_t dyn_range_prop;
#endif
} spectrum_analyzer_t;

typedef struct {
    // number of samples per second [DEFAULT: 10000]
    uint32_t sample_rate;
    // relative amplitude of the signal, 1.0 == 100% of the max value [DEFAULT: 1.0]
    float amplitude;
    // optional power modifier, used to adjust thresholds relative to 1.0. [DEFAULT: 1.0]
    float power_modifier;
    // idle_threshold = (amplitude * idle_threshold_factor) * power_modifier [DEFAULT: 1.5]
    float idle_threshold_factor;
    // active_threshold = (amplitude * active_threshold_factor) * power_modifier [DEFAULT: 3.5]
    float active_threshold_factor;
    // dynamic_range = (amplitude * dynamic_range) * power_modifier [DEFAULT: 400]
    float dynamic_range_factor;
    // if true, spectrum will automatically compute when it receieves enough samples
    // if false, spectrum will only compute when spectrum_compute() is called
    // [DEFAULT: false]
    bool auto_compute;
    // minimum frequency to consider a valid tone [DEFAULT: 40]
    uint32_t min_freq;
    // maximum frequency to consider a valid tone [DEFAULT: 5000]
    uint32_t max_freq;
    // if true, spectrum will re-compute continuous samples adjusting values based on previous results
    // if false, spectrum will compute each sample independently
    // setting this true can lead to smoother results, but can also lead to false positives and 
    // errors when rapidly changing tones
    // it true, tone changes will be sharp and abrupt but more responsive and accurate
    // [DEFAULT: false]
    bool adjust_analysis;
} spectrum_analyzer_config_t;

#define SPECTRUM_CONFIG_DEFAULT \
    .sample_rate = SPECTRUM_SAMPLE_RATE_DEFAULT, \
    .amplitude = SPECTRUM_AMPLITUDE_DEFAULT, \
    .auto_compute = false, \
    .idle_threshold_factor = SPECTRUM_IDLE_THRESHOLD_FACTOR_DEFAULT, \
    .active_threshold_factor = SPECTRUM_ACTIVE_THRESHOLD_FACTOR_DEFAULT, \
    .power_modifier = SPECTRUM_POWER_MODIFIER_DEFAULT, \
    .dynamic_range_factor = SPECTRUM_DYNAMIC_RANGE_FACTOR_DEFAULT, \
    .min_freq = SPECTRUM_MIN_VALID_FREQ_DEFAULT, \
    .max_freq = SPECTRUM_MAX_VALID_FREQ_DEFAULT, \
    .adjust_analysis = false
    
#define SPECTRUM_CONFIG(...) CONFIG(spectrum_analyzer_config_t, SPECTRUM_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

spectrum_analyzer_t *spectrum_create(spectrum_analyzer_config_t *config);
code_t spectrum_init(spectrum_analyzer_t *self, spectrum_analyzer_config_t *config);
float spectrum_get_dynamic(spectrum_analyzer_t *self, float freq, float abs_pwr);
void spectrum_compute(spectrum_analyzer_t *self);
code_t spectrum_begin_capture(spectrum_analyzer_t *self);
void spectrum_capture_sample(spectrum_analyzer_t *self, float v);
void spectrum_reset(spectrum_analyzer_t *self);

#endif