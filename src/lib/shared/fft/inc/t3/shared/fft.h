#pragma once


#include "t3_common.h"
#include "t3/props.h"


#if OS_CAPS(CORE_FFT)

#define FFT_IMPL_KISSFFT 1
#define STFT_ENABLED 0

#ifdef FFT_IMPL_KISSFFT
#include "t3/lib/kiss_fft.h"
#include "t3/lib/kiss_fftr.h"
#else
#include "t3/lib/pocketfft.h"
#endif

#if STFT_ENABLED
#define STFT_WINDOW_SIZE (FFT_SAMPLE_SIZE / 4)
#define STFT_FRAME_SIZE (STFT_WINDOW_SIZE * 2)
#define STFT_WINDOW_PAD ((STFT_FRAME_SIZE - STFT_WINDOW_SIZE) / 2)
#define STFT_HOP_LENGTH (STFT_WINDOW_SIZE / 2)
#define STFT_WINDOW_COUNT (FFT_SAMPLE_SIZE / STFT_WINDOW_SIZE)
#else
#define STFT_WINDOW_SIZE (0)
#define STFT_FRAME_SIZE (0)
#define STFT_HOP_LENGTH (0)
#endif

#define FFT_DC_OFFSET .5f
#define FFT_SAMPLE_SIZE 512

#if OS_CAPS(CORE_PROPS)
extern prop_t fft_dc_offset_prop;
extern prop_t fft_sample_size_prop;
#endif

#ifdef FFT_IMPL_KISSFFT
typedef kiss_fft_scalar fft_real_t;
typedef kiss_fft_cpx fft_complex_t;
typedef fft_real_t fft_input_t;
typedef fft_complex_t fft_output_t;
#else
typedef double fft_real_t;
typedef double fft_complex_t;
#endif

void fft_init();

STARTUP_TASK(fft_init, TASK_PRIORITY_DEFAULT, NULL);

#endif