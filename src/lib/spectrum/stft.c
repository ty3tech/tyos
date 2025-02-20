/*
spectrum - quick an dirty spectrum analyzer
Written in 2012 by <Ahmet Inan> <xdsopl@googlemail.com>
To the extent possible under law, the author(s) have dedicated all copyright and related and neighboring rights to this software to the public domain worldwide. This software is distributed without any warranty.
You should have received a copy of the CC0 Public Domain Dedication along with this software. If not, see <http://creativecommons.org/publicdomain/zero/1.0/>.
*/

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "t3/shared/fft.h"
#ifdef FFT_IMPL_KISSFFT
#include "t3/lib/kiss_fft.h"
#include "t3/lib/kiss_fftr.h"
#else
#include "t3/lib/pocketfft.h"
#endif
#include "t3/lib/spectrum/window.h"
#include "t3/lib/spectrum/trans.h"


#if OS_CAPS(CORE_STFT)

#ifndef FFT_SAMPLE_SIZE
#define FFT_SAMPLE_SIZE 1024
#endif

struct stft {
#ifdef FFT_IMPL_KISSFFT
    kiss_fftr_cfg cfg;
#else
	rfft_plan plan;
#endif
	struct trans base;
	fft_input_t in[FFT_SAMPLE_SIZE];
	fft_input_t tmp[STFT_FRAME_SIZE];
	fft_real_t win[STFT_FRAME_SIZE];
	fft_output_t out[STFT_FRAME_SIZE];
	int bins, samples;
};

void slide_stft(struct trans *trans, fft_real_t *in, int N)
{
	struct stft *stft = (struct stft *)trans->data;
	memmove(stft->in + N, stft->in, sizeof(fft_real_t) * (stft->samples - N));
	memcpy(stft->in, in, sizeof(fft_real_t) * N);
	for (int i = 0; i < stft->samples; i++)
		stft->tmp[i] = stft->win[i] * stft->in[i];
#ifdef FFT_IMPL_KISSFFT
    kiss_fftr(stft->cfg, stft->tmp, stft->out);
#else
	rfft_forward(stft->plan, stft->tmp, 1.0);
#endif
	// fftwf_execute(stft->plan);
}

void get_stft(struct trans *trans, fft_output_t *out)
{
	struct stft *stft = (struct stft *)trans->data;
	for (int i = 0; i < stft->bins; i++) {
#ifdef FFT_IMPL_KISSFFT
		out[i].r = fabsf(stft->out[i].r);
		out[i].i = fabsf(stft->out[i].i);
#else
		out[i] = fabs(stft->out[i+1]);
#endif
	}
}

void free_stft(struct trans *trans)
{
	struct stft *stft = (struct stft *)trans->data;
#ifdef FFT_IMPL_KISSFFT
	KISS_FFT_FREE(&stft->cfg); // necessary?
#else
	destroy_rfft_plan(stft->plan);
#endif
	// free(stft->out);
	// free(stft->tmp);
	// free(stft->in);
	// free(stft->win);
	free(stft);
}

struct trans *create_stft(int bins)
{
	struct stft *stft = (struct stft *)malloc(sizeof(struct stft));
	stft->base.free = free_stft;
	stft->base.slide = slide_stft;
	stft->base.get = get_stft;
	stft->base.data = (void *)stft;
	stft->bins = bins;
	int samples = bins * 2;
	stft->samples = samples;
	// stft->in = (fft_input_t *)malloc(sizeof(fft_input_t) * samples);
	// stft->tmp = (fft_input_t *)malloc(sizeof(fft_input_t) * samples);
	memset(stft->in, 0, sizeof(fft_input_t) * samples);
	// stft->out = (fft_output_t *)malloc(sizeof(fft_output_t) * (bins + 1));
#ifdef FFT_IMPL_KISSFFT
	stft->cfg = kiss_fftr_alloc(FFT_SAMPLE_SIZE, 0, 0, 0);
#else
	stft->plan = make_rfft_plan(bins);
#endif
	// stft->plan = fftwf_plan_dft_r2c_1d(samples, stft->tmp, stft->out, FFTW_ESTIMATE | FFTW_PRESERVE_INPUT);
	// stft->win = (fft_real_t *)malloc(sizeof(fft_real_t) * samples);
	fft_real_t sum = 0.0f;
	for (int i = 0; i < samples; i++) {
		stft->win[i] = gauss(i, samples|1, 0.2f);
		sum += stft->win[i];
	}
	for (int i = 0; i < samples; i++)
		stft->win[i] /= sum;
	return (struct trans *)&(stft->base);
}

#endif