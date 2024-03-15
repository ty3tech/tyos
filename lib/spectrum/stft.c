/*
spectrum - quick an dirty spectrum analyzer
Written in 2012 by <Ahmet Inan> <xdsopl@googlemail.com>
To the extent possible under law, the author(s) have dedicated all copyright and related and neighboring rights to this software to the public domain worldwide. This software is distributed without any warranty.
You should have received a copy of the CC0 Public Domain Dedication along with this software. If not, see <http://creativecommons.org/publicdomain/zero/1.0/>.
*/

#include <math.h>
#include <stdlib.h>
#include <string.h>
// #include <fftw3.h>
#include "t3/lib/pocketfft.h"
#include "t3/lib/spectrum/window.h"
#include "t3/lib/spectrum/trans.h"

struct stft {
	struct trans base;
	double *in, *tmp, *win;
	double *out;
	rfft_plan plan;
	int bins, samples;
};

void slide_stft(struct trans *trans, double *in, int N)
{
	struct stft *stft = (struct stft *)trans->data;
	memmove(stft->in + N, stft->in, sizeof(double) * (stft->samples - N));
	memcpy(stft->in, in, sizeof(double) * N);
	for (int i = 0; i < stft->samples; i++)
		stft->tmp[i] = stft->win[i] * stft->in[i];
	rfft_forward(stft->plan, stft->tmp, 1.0);
	// fftwf_execute(stft->plan);
}

void get_stft(struct trans *trans, double *out)
{
	struct stft *stft = (struct stft *)trans->data;
	for (int i = 0; i < stft->bins; i++)
		out[i] = fabs(stft->out[i+1]);
}

void free_stft(struct trans *trans)
{
	struct stft *stft = (struct stft *)trans->data;
	destroy_rfft_plan(stft->plan);
	free(stft->out);
	free(stft->tmp);
	free(stft->in);
	free(stft->win);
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
	stft->in = (double *)malloc(sizeof(double) * samples);
	stft->tmp = (double *)malloc(sizeof(double) * samples);
	memset(stft->in, 0, sizeof(double) * samples);
	stft->out = (double *)malloc(sizeof(double) * (bins + 1));
	stft->plan = make_rfft_plan(bins);
	// stft->plan = fftwf_plan_dft_r2c_1d(samples, stft->tmp, stft->out, FFTW_ESTIMATE | FFTW_PRESERVE_INPUT);
	stft->win = (double *)malloc(sizeof(double) * samples);
	double sum = 0.0f;
	for (int i = 0; i < samples; i++) {
		stft->win[i] = gauss(i, samples|1, 0.2f);
		sum += stft->win[i];
	}
	for (int i = 0; i < samples; i++)
		stft->win[i] /= sum;
	return (struct trans *)&(stft->base);
}

