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

static void __print_result(spectrum_t *self, int i, bool print_neighbors) {
    printf("FREQ[%i]: I=%i, F=%0.2f, AP=%0.2f, RP=%0.2f\n", i, self->main_freqs[i].index, self->main_freqs[i].freq, 
        self->main_freqs[i].abs_pwr, self->main_freqs[i].rel_pwr);

    if (print_neighbors) {
        printf("  FREQ[%i-1] I/F/AP: %i / %0.2f / %0.2f / %0.2f\n", i, self->main_freqs[i].index - 1, self->fft_freqs[self->main_freqs[i].index - 1], 
            self->samples[self->main_freqs[i].index - 1]);
        printf("  FREQ[%i+1] I/F/AP: %i / %0.2f / %0.2f / %0.2f\n", i, self->main_freqs[i].index + 1, self->fft_freqs[self->main_freqs[i].index + 1], 
            self->samples[self->main_freqs[i].index + 1]);
    }
}

static void __print_all_results(spectrum_t *self) {
    printf("!!==== compute_cnt: %i ====!!\n", self->compute_cnt);
    for (int i = 0; i < MAIN_FREQ_COUNT; i++) {
        __print_result(self, i, true);
    }
}

static void __spectrum_result_validate(spectrum_t *self, int index) {
    spectral_freq_t *result = &self->main_freqs[index];

    if (isnanf(result->abs_pwr) || result->abs_pwr < 0) {
        printf("\nfreq[%i]: invalid abs_pwr: %0.2f\n", index, result->abs_pwr);
        __print_all_results(self);
    } else if (isnanf(result->rel_pwr) || result->rel_pwr < 0 || result->rel_pwr > 1) {
        raise_error_msg("\nfreq[%i]: invalid rel_pwr: %0.2f\n", index, result->rel_pwr);
        __print_all_results(self);
    } else if (isnanf(result->freq) || result->freq < 0 || result->freq > MAX_VALID_FREQ || result->freq < MIN_VALID_FREQ) {
        raise_error_msg("\nfreq[%i]: invalid freq: %0.2f\n", index, result->freq);
        __print_all_results(self);
    } else if (result->index < 0 || result->index > SAMPLE_SIZE / 2) {
        raise_error_msg("\nfreq[%i]: invalid index: %0.2f\n", index, result->index);
        __print_all_results(self);
    }
}

static void __combine_results(spectral_freq_t *prev, float freq, float power) {
#if LOG_DEBUG
    printf("combining result (f=%0.2f ap=%0.2f) with (f=%0.2f, ap=%02f)\n", prev->freq, prev->abs_pwr, freq, power);
#endif
    prev->abs_pwr = (prev->abs_pwr + power) / 2;
    prev->freq = (prev->freq + freq) / 2;
}

static void __adjust_freq(spectrum_t *self, int i) {
    float prev_pow = 0, next_pow = 0, pdiff = 0, fdiff = 0, init_freq = 0, init_pwr = 0;
    spectral_freq_t *from = &self->main_freqs[i];

    if (from->index > 0) {
        prev_pow = self->samples[from->index - 1];
    }
    if (from->index < SAMPLE_SIZE) {
        next_pow = self->samples[from->index + 1];
    }

    spectral_freq_t *to;
    if (prev_pow > next_pow) {
        to = &self->main_freqs[from->index - 1];
    } else {
        to = &self->main_freqs[from->index + 1];
    }

    pdiff = to->abs_pwr / from->abs_pwr;

    if (pdiff > 1) {
#if LOG_DEBUG
        printf("replaced freq[%i] (%0.2f/%0.2f) with[%i] (%0.2f/%0.2f)\n", from->index, from->freq, from->abs_pwr,
            to->index, to->freq, to->abs_pwr);
#endif
        from->abs_pwr = to->abs_pwr;
        from->freq = to->freq;
        from->index = to->index;
#if LOG_DEBUG
        printf("ERROR: adjusting freq[%i] (%0.2f/%0.2f) by %0.2f toward[%i] (%0.2f/%0.2f), but pwr is greater\n", freq_index, *freq, *pwr, ito, target_freq, target_pow, tfreq);
        __print_all_results(self);
#endif
    } else if (pdiff > 0) {
        fdiff = (to->freq - from->freq) / 2;
        fdiff *= pdiff;
        pdiff = (to->abs_pwr / 2) * pdiff;

        init_freq = from->freq;
        init_pwr = from->abs_pwr;

        from->freq += fdiff;
        from->abs_pwr += pdiff;

#if LOG_DEBUG
        printf("adjusted freq[%i] (%0.2f) by %0.2f toward[%i] (%0.2f), from: %0.2f to %0.2f\n", from->index, from->freq,
            fdiff, to->index, to->freq, init_freq, from->freq);
        printf("adjusted pwr[%i] (%0.2f) by %0.2f toward[%i] %0.2f, from: %0.2f to %0.2f\n", from->index, from->abs_pwr, 
            pdiff, to->index, to->abs_pwr, init_pwr, from->abs_pwr);
#endif
    } else {
#if LOG_DEBUG
        printf("cannot adjust freq[%i] (%0.2f/%0.2f), pdiff=%0.2f\n", from->index, from->freq, from->abs_pwr, pdiff);
#endif
    }
}

// static void __adjust_freq(spectrum_t *self, int freq_index, float *freq, float *pwr) {
//     float prev_freq, prev_pow, next_freq, next_pow, pdiff, fdiff, tfreq, tpow, init_freq, init_pwr;
//     int ito;
//     prev_freq = self->fft_freqs[freq_index - 1];
//     prev_pow = self->samples[freq_index - 1];
//     next_freq = self->fft_freqs[freq_index + 1];
//     next_pow = self->samples[freq_index + 1];

//     if (prev_pow > next_pow) {
//         ito = freq_index - 1;
//         // pdiff = -prev_pow / *pwr;
//         // fdiff = ((*freq - prev_freq) / 2) * pdiff;
//         // pdiff = ((prev_pow / 2) * pdiff);
//         // tfreq = prev_freq;
//         // tpow = prev_pow;
//     } else {
//         ito = freq_index + 1;
//         // pdiff = next_pow / *pwr;
//         // fdiff = ((next_freq - *freq) / 2) * pdiff;
//         // pdiff = ((next_pow / 2) * pdiff);
//         // tfreq = next_freq;
//         // tpow = next_pow;
//     }

//     float target_freq = self->fft_freqs[ito];
//     float target_pow = self->samples[ito];
//     pdiff = target_pow / *pwr;

//     if (pdiff > 1) {

//         printf("ERROR: adjusting freq[%i] (%0.2f/%0.2f) by %0.2f toward[%i] (%0.2f/%0.2f), but pwr is greater\n", freq_index, *freq, *pwr, ito, target_freq, target_pow, tfreq);
//         __print_all_results(self);
//     } else {
//         fdiff = target_freq - *freq;
//         fdiff *= pdiff;
//         pdiff = target_pow * pdiff;

//         init_freq = *freq;
//         init_pwr = *pwr;

//         *freq += fdiff;
//         *pwr += pdiff;

//         printf("adjusted freq[%i] by %0.2f toward[%i] %0.2f, from: %0.2f to %0.2f\n", freq_index, fdiff, ito, tfreq, init_freq, *freq);
//         printf("adjusted pwr[%i] by %0.2f toward[%i] %0.2f, from: %0.2f to %0.2f\n", freq_index, pdiff, ito, tpow, init_pwr, *pwr);
//     }
// }

static void __promote_result(spectrum_t *self, int index) {
    int offset = 1;

    while (index > 0 && self->main_freqs[index].abs_pwr > self->main_freqs[index - 1].abs_pwr) {
        // TODO: shuffle the result[index] forward until it is properly sorted in the list again
        spectral_freq_t *replace = &self->main_freqs[index - 1];
        self->main_freqs[index - 1] = self->main_freqs[index];
        self->main_freqs[index] = *replace;
        index -= 1;
#if LOG_DEBUG
        printf("promoted result %i to %i, and %i to %i\n", index, index - 1, index - 1, index);
#endif
    }
}

void spectrum_compute(spectrum_t *self) {
    kiss_fftr(self->cfg, self->samples, self->output);
    
    int i;
    float freq = 0;
    float max1 = 0, max2 = 0, max3 = 0, max4 = 0;
    int imax1 = 0, imax2 = 0, imax3 = 0, imax4 = 0;
    float power = 0;
    for (i = 0; i < SAMPLE_SIZE / 2; i++) {
        freq = self->fft_freqs[i];

        if (freq < MIN_VALID_FREQ || freq > MAX_VALID_FREQ) {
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

    if (total_pwr < self->idle_threshold || max1 <= 0) {
        if (self->compute_cnt > 0) {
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
#if LOG_DEBUG
            printf("++ merging results\n");
#endif
            for (int ii = 0; ii < MAIN_FREQ_COUNT; ii++) {
                merged = false;

                for (i = 0; i < MAIN_FREQ_COUNT; i++) {
                    // try to merge with existing freq first
                    if (self->main_freqs[i].index == imaxes[ii]) {
                        adj_freq = self->fft_freqs[imaxes[ii]];
                        adj_abs_pwr = maxes[ii];
                        
                        __combine_results(&self->main_freqs[i], adj_freq, adj_abs_pwr);

                        __adjust_freq(self, i);
                        // adj_rel_pwr = adj_abs_pwr / total_pwr;
                        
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
#if LOG_DEBUG
            printf("++ creating new results\n");
#endif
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
                __adjust_freq(self, i);

                total_pwr += self->main_freqs[i].abs_pwr;
            }
        }
        
        for (i = 0; i < MAIN_FREQ_COUNT; i++) {
            self->main_freqs[i].rel_pwr = self->main_freqs[i].abs_pwr / total_pwr;

            __spectrum_result_validate(self, i);
        }

#if LOG_DEBUG
        for (i = 0; i < MAIN_FREQ_COUNT; i++) {
            printf("FREQ[%i] I/F/AP/RP:     %i / %0.2f / %0.2f / %0.2f\n", i, self->main_freqs[i].index, self->main_freqs[i].freq, 
                self->main_freqs[i].abs_pwr, self->main_freqs[i].rel_pwr);
            printf("  FREQ[%i-1] I/F/AP/RP: %i / %0.2f / %0.2f / %0.2f\n", i, self->main_freqs[i].index - 1, self->fft_freqs[self->main_freqs[i].index - 1], 
                self->samples[self->main_freqs[i].index - 1], self->samples[self->main_freqs[i].index - 1] / total_pwr);
            printf("  FREQ[%i+1] I/F/AP/RP: %i / %0.2f / %0.2f / %0.2f\n", i, self->main_freqs[i].index + 1, self->fft_freqs[self->main_freqs[i].index + 1], 
                self->samples[self->main_freqs[i].index + 1], self->samples[self->main_freqs[i].index + 1] / total_pwr);
        }

        printf("\n");
#endif
        self->compute_cnt++;
    }
    
    __spectrum_sample_reset(self);
}

spectrum_t *spectrum_create(uint32_t sample_rate, float amplitude, float idle_threshold, bool auto_compute) {
    spectrum_t *self = talloc(sizeof(spectrum_t));
    self->sample_rate = sample_rate;
    self->amplitude = amplitude;
    self->auto_compute = auto_compute;
    self->compute_cnt = 0;
    self->is_idle = true;

    self->idle_threshold = (self->amplitude * IDLE_THRESHOLD_FACTOR) * idle_threshold;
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
