// #include "t3/core.h"
// #include "t3/log.h"
// #include "t3/lib/spectrum/trans.h"

// #define BINS (512)
// #define STEP (64)
// static const int channels = 1;
// static int pause;
// static int rainbow = 1;
// static int log_power = 1;
// static int log_freq = 1;
// static int norm_vis = 0;
// static double rate = 20000;


// void spectrum2() {
//     short *buff = (short *)talloc(sizeof(short) * channels * STEP);
// 	double *in = (double *)talloc(sizeof(double) * STEP);
// 	double *out = (double *)talloc(sizeof(double) * BINS);

//     debug("creating stft ..");
// 	struct trans *stft = create_stft(BINS);

// 	double max_hist_seconds = 0.5;
// 	int max_hist_size = (max_hist_seconds * rate) / STEP;
// 	double *max_hist = (double *)talloc(sizeof(double) * max_hist_size);
// 	int max_hist_last = 0;
// 	for (int i = 0; i < max_hist_size; i++)
// 		max_hist[i] = 0.0;

// 	uint64_t cnt = 0;
// 	for (;;) {
// 		if (pause)
// 			continue;

// 		// for (int i = 0; i < h; i++)
// 		// 	memmove(fbp + w * i, fbp + w * i + 1, sizeof(uint32_t) * (w - 1));

// 		// if (!read_pcm(pcm, buff, STEP))
// 		// 	memset(buff, 0, sizeof(short) * channels * STEP);

// 		for (int i = 0; i < STEP; i++)
// 			in[i] = (double)buff[((STEP-1)-i) * channels] / 32768.0;


// 		struct trans *trans = stft;

// #if 0
// 		slide_trans(trans, in, STEP);
// #else
// 		slide_trans(stft, in, STEP);
// #endif
// 		get_trans(trans, out);

// 		double max_tmp = 0.0;
// 		for (int i = 0; i < max_hist_size; i++)
// 			max_tmp = max_tmp > max_hist[i] ? max_tmp : max_hist[i];
// 		double rec_max = 1.0 / (max_tmp ? max_tmp : 1.0);

// 		double max_power = 0.0;
// 		for (int i = 0; i < BINS; i++) {
// 			double power = out[i] * out[i];
// 			max_power = max_power < power ? power : max_power;
// 			if (norm_vis)
// 				power *= rec_max;
// 			double decibel = 10.0f * log10(fmax(0.000001f, power));
// 			double val = power;
// 			if (log_power)
// 				val = 1.0f + fmin(fmaxf(decibel, -60.0f), 0.0f) / 60.0f;
// 		}
// 		max_hist[max_hist_last] = max_power;
// 		max_hist_last = (max_hist_last + 1) % max_hist_size;
// 	}
// }