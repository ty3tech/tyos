#include "t3/spectrum.h"


#define AMPLITUDE 1.0


static void __spectrum_sample_reset(spectrum_t *self) {
    self->N = 0;
    self->start = (double)time_us_64();
}

static void __spectrum_result_reset(spectral_freq_t *result) {
    result->abs_pwr = 0;
    result->freq = 0;
    result->index = 0;
    result->rel_pwr = 0;
}

static void __spectrum_reset(spectrum_t *self) {
    __spectrum_sample_reset(self);
    for (int i = 0; i < MAIN_FREQ_COUNT; i++) {
        __spectrum_result_reset(&self->main_freqs[i]);
        __spectrum_result_reset(&self->avg_freqs[i]);
        __spectrum_result_reset(&self->totals[i]);
    }
    self->is_idle = true;
    self->compute_cnt = 0;
}

static void spectrum_combine_results(spectral_freq_t prev, float freq, float power) {
    prev.abs_pwr = (prev.abs_pwr + power) / 2;
    prev.freq = (prev.freq + freq) / 2;
}

static void spectrum_adjust_freq(spectrum_t *self, int freq_index, float *freq, float *pwr) {
    float prev_freq, prev_pow, next_freq, next_pow, pdiff, fdiff, tfreq, tpow;

    prev_freq = self->fft_freqs[freq_index - 1];
    prev_pow = self->samples[freq_index - 1];
    next_freq = self->fft_freqs[freq_index + 1];
    next_pow = self->samples[freq_index + 1];

    if (prev_pow > next_pow) {
        pdiff = -prev_pow / *pwr;
        fdiff = ((*freq - prev_freq) / 2) * pdiff;
        pdiff = ((prev_pow / 2) * pdiff);
        tfreq = prev_freq;
        tpow = prev_pow;
    } else {
        pdiff = next_pow / *pwr;
        fdiff = ((next_freq - *freq) / 2) * pdiff;
        pdiff = ((next_pow / 2) * pdiff);
        tfreq = next_freq;
        tpow = next_pow;
    }

    *freq += fdiff;
    *pwr += pdiff;

    // printf("adjusted freq[%i] by %0.2f toward %0.2f\n", freq_index, fdiff, tfreq);
    // printf("adjusted pwr[%i] by %0.2f toward %0.2f\n", freq_index, pdiff, tpow);
}

static void __promote_result(spectrum_t *self, int index) {
    int offset = 1;

    while (index > 0 && self->main_freqs[index].abs_pwr > self->main_freqs[index - 1].abs_pwr) {
        // TODO: shuffle the result[index] forward until it is properly sorted in the list again
        spectral_freq_t *replace = &self->main_freqs[index - 1];
        self->main_freqs[index - 1] = self->main_freqs[index];
        self->main_freqs[index] = *replace;
        index -= 1;
        // printf("shifted result %i to %i, and %i to %i\n", index, index - 1, index - 1, index);
    }
}

void spectrum_compute(spectrum_t *self) {
    kiss_fftr(self->cfg, self->samples, self->output);

    float idle_thresh = self->amplitude * 500;
    
    int i;
    float freq = 0;
    float max1 = 0, max2 = 0, max3 = 0, max4 = 0;
    int imax1 = 0, imax2 = 0, imax3 = 0, imax4 = 0;
    float power = 0;
    for (i = 0; i < SAMPLE_SIZE / 2; i++) {
        freq = self->fft_freqs[i];

        if (freq < 80 || freq > 5000) {
            continue;
        }
        power = self->output[i].r * self->output[i].r + self->output[i].i * self->output[i].i;
        // power = self->output[i].r * self->output[i].r;

        if (isnanf(power) || isinff(power) || power < 0) {
            power = 0;
        }
        self->samples[i] = power;
        // printf("sample[%i]|freq[%0.2f]: in=%0.2f, out=%0.2f\n", i, self->freq_res * i, self->samples[i], power);
        
        if (power > max1) {
            max4 = max3;
            imax4 = imax3;
            max3 = max2;
            imax3 = imax2;
            max2 = max1;
            imax2 = imax1;
            max1 = power;
            imax1 = i;
            // printf("new max1[%i]: %0.2f, r=%0.2f, i=%0.2f\n", i, power, self->output[i].r, self->output[i].i);
        } else if (power > max2) {
            max4 = max3;
            imax4 = imax3;
            max3 = max2;
            imax3 = imax2;
            max2 = power;
            imax2 = i;
        } else if (power > max3) {
            max4 = max3;
            imax4 = imax3;
            max3 = power;
            imax3 = i;
        } else if (power > max4) {
            max4 = power;
            imax4 = i;
        }
    }

    float total_pwr = max1 + max2 + max3 + max4;


    if (total_pwr < idle_thresh || max1 <= 0) {
        if (!self->is_idle) {
            __spectrum_reset(self);
        }
    } else {
        // printf("FFT: idle_thresh=%0.2f, total_power=%0.2f\n", idle_thresh, total_pwr);
        
        self->is_idle = false;

        float maxes[MAIN_FREQ_COUNT] = { max1, max2, max3, max4 };
        int imaxes[MAIN_FREQ_COUNT] = { imax1, imax2, imax3, imax4 };
        float adj_freq = 0, adj_abs_pwr = 0, adj_rel_pwr = 0;
        bool merged = false;

        // printf("FFT: idle_thresh=%0.2f, total_power=%0.2f\n", idle_thresh, total_pwr);

        if (self->compute_cnt > 0) {
            // printf("++ merging results\n");
            for (int ii = 0; ii < MAIN_FREQ_COUNT; ii++) {
                merged = false;

                for (i = 0; i < MAIN_FREQ_COUNT; i++) {
                    // try to merge with existing freq first
                    if (self->main_freqs[i].index == imaxes[ii]) {
                        adj_freq = self->fft_freqs[imaxes[ii]];
                        adj_abs_pwr = maxes[ii];
                        spectrum_adjust_freq(self, imaxes[ii], &adj_freq, &adj_abs_pwr);
                        adj_rel_pwr = adj_abs_pwr / total_pwr;
                        
                        spectrum_combine_results(self->main_freqs[i], adj_freq, maxes[ii]);
                        merged = true;
                        // printf("combined freq[%i] %0.2f with new result\n", imaxes[ii], self->fft_freqs[imaxes[ii]]);
                        __promote_result(self, i);
                        break;
                    }
                }

                if (!merged) {
                    // if not found, see if it overpowers any existing freq
                    for (i = 0; i < MAIN_FREQ_COUNT; i++) {
                        if (maxes[ii] > self->main_freqs[i].abs_pwr) {
                            // printf("replacing freq[%i] %0.2f with new freq[%i]: %0.2f\n", i, self->main_freqs[i].freq, imaxes[ii], self->fft_freqs[imaxes[ii]]);
                            self->main_freqs[i].abs_pwr = maxes[ii];
                            self->main_freqs[i].index = imaxes[ii];
                            self->main_freqs[i].freq = self->fft_freqs[imaxes[ii]];
                            merged = true;
                            __promote_result(self, i);
                            break;
                        }
                    }
                }

                // if (!merged) {
                //     printf("unable to merge freq[%i] I/F/AP: %i / %0.2f / %0.2f\n", ii, imaxes[ii], self->fft_freqs[imaxes[ii]], maxes[ii]);
                // }
            }

            total_pwr = 0;
            for (i = 0; i < MAIN_FREQ_COUNT; i++) {
                total_pwr += self->main_freqs[i].abs_pwr;
            }

            for (i = 0; i < MAIN_FREQ_COUNT; i++) {
                self->main_freqs[i].rel_pwr = self->main_freqs[i].abs_pwr / total_pwr;
            }
        } else {
            // printf("++ creating new results\n");
            self->main_freqs[0].abs_pwr = max1;
            self->main_freqs[0].rel_pwr = max1 / total_pwr;
            self->main_freqs[0].freq = self->fft_freqs[imax1];
            self->main_freqs[0].index = imax1;
            self->main_freqs[1].abs_pwr = max2;
            self->main_freqs[1].rel_pwr = max2 / total_pwr;
            self->main_freqs[1].freq = self->fft_freqs[imax2];
            self->main_freqs[1].index = imax2;
            self->main_freqs[2].abs_pwr = max3;
            self->main_freqs[2].rel_pwr = max3 / total_pwr;
            self->main_freqs[2].freq = self->fft_freqs[imax3];
            self->main_freqs[2].index = imax3;
            self->main_freqs[3].abs_pwr = max4;
            self->main_freqs[3].rel_pwr = max4 / total_pwr;
            self->main_freqs[3].freq = self->fft_freqs[imax4];
            self->main_freqs[3].index = imax4;

            total_pwr = 0;

            for (i = 0; i < MAIN_FREQ_COUNT; i++) {
                spectrum_adjust_freq(self, imaxes[i], &self->main_freqs[i].freq, &self->main_freqs[i].abs_pwr);
                total_pwr += self->main_freqs[i].abs_pwr;

                // prev_freq = self->fft_freqs[imaxes[i] - 1];
                // prev_pow = self->samples[imaxes[i] - 1];
                // next_freq = self->fft_freqs[imaxes[i] + 1];
                // next_pow = self->samples[imaxes[i] + 1];

                // if (prev_pow > next_pow) {
                //     pdiff = prev_pow / self->main_freqs[i].abs_pwr;
                //     fdiff = -((self->main_freqs[i].freq - prev_freq) / 2) * pdiff;
                // } else {
                //     pdiff = next_pow / self->main_freqs[i].abs_pwr;
                //     fdiff = ((next_freq - self->main_freqs[i].freq) / 2) * pdiff;
                // }

                // self->main_freqs[i].freq += fdiff;
                // printf("adjusted freq[%i] by %0.2f\n", i, fdiff);
            }
        }
        
        // float prev_freq, prev_pow, next_freq, next_pow, pdiff, fdiff;

        for (i = 0; i < MAIN_FREQ_COUNT; i++) {
            self->main_freqs[i].rel_pwr = self->main_freqs[i].abs_pwr / total_pwr;
        }

        // for (i = 0; i < MAIN_FREQ_COUNT; i++) {
        //     printf("FREQ[%i] I/F/AP/RP:     %i / %0.2f / %0.2f / %0.2f\n", i, self->main_freqs[i].index, self->main_freqs[i].freq, 
        //         self->main_freqs[i].abs_pwr, self->main_freqs[i].rel_pwr);
        //     printf("  FREQ[%i-1] I/F/AP/RP: %i / %0.2f / %0.2f / %0.2f\n", i, self->main_freqs[i].index - 1, self->fft_freqs[self->main_freqs[i].index - 1], 
        //         self->samples[self->main_freqs[i].index - 1], self->samples[self->main_freqs[i].index - 1] / total_pwr);
        //     printf("  FREQ[%i+1] I/F/AP/RP: %i / %0.2f / %0.2f / %0.2f\n", i, self->main_freqs[i].index + 1, self->fft_freqs[self->main_freqs[i].index + 1], 
        //         self->samples[self->main_freqs[i].index + 1], self->samples[self->main_freqs[i].index + 1] / total_pwr);
        // }

        self->compute_cnt++;

        // printf("\n");
    }
    
    __spectrum_sample_reset(self);
}

spectrum_t *spectrum_create(uint32_t sample_rate, float amplitude, bool auto_compute) {
    spectrum_t *self = talloc(sizeof(spectrum_t));
    self->sample_rate = sample_rate;
    self->amplitude = amplitude;
    self->auto_compute = auto_compute;
    self->compute_cnt = 0;
    self->is_idle = true;

    int i;

    // freq resolution determines the frequencies of each fft bin and space between them
    self->freq_res = sample_rate / SAMPLE_SIZE;
    for (i = 0; i < SAMPLE_SIZE; i++) {
        self->fft_freqs[i] = self->freq_res * i;
        // printf("added freq: %f\n", self->fft_freqs[i]);
    }

    self->cfg = kiss_fftr_alloc(SAMPLE_SIZE, false, 0, 0);

    __spectrum_reset(self);

    return self;
}

void spectrum_capture_sample(spectrum_t *self, float v) {
    self->samples[self->N] = v;
    // self->samples[self->N].re = v;
    // self->samples[self->N].im = v;
    self->N++;

    // if (self->N % 100 == 0) {
    //     printf("captured %i samples\n", self->N);
    // }

    if (self->auto_compute && self->N == SAMPLE_SIZE) {
        spectrum_compute(self);
    }
}

void spectrum_dispose(spectrum_t **self) {
    if (self && *self) {
        free(*self);
        self = NULL;
    }
}
