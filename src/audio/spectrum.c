#include "t3/spectrum.h"


#define AMPLITUDE 1.0


void spectrum_reset(spectrum_t *self) {
    self->N = 0;
    self->start = (double)time_us_64();
}

void spectrum_compute(spectrum_t *self) {
    // float max_freq = (float)self->sample_rate / 2;
    // float bucket_width = max_freq / self->N;
    // printf("calculating spectrum, max_freq=%f, freq_res=%f\n", max_freq, self->freq_res);
    kiss_fftr(self->cfg, self->samples, self->output);
    
    int i;
    float max1 = 0, max2 = 0, max3 = 0, max4 = 0;
    int imax1 = 0, imax2 = 0, imax3 = 0, imax4 = 0;
    // float max = -MAXFLOAT;
    // float min = MAXFLOAT;
    float power = 0;
    for (i = 0; i < SAMPLE_SIZE / 2; i++) {
        power = self->output[i].r * self->output[i].r + self->output[i].i * self->output[i].i;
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

        // if (power > max && power != INFINITY) {
        //     max = power;
        //     imax = i;
        // } else if (power < min && power != -INFINITY) {
        //     min = power;
        //     imin = i;
        // }
    }

    float total_pwr = max1 + max2 + max3 + max4;
    int imaxes[MAIN_FREQ_COUNT] = { imax1, imax2, imax3, imax4 };

    self->main_freqs[0].abs_pwr = max1;
    self->main_freqs[0].rel_pwr = max1 / total_pwr;
    self->main_freqs[0].freq = self->fft_freqs[imax1];
    self->main_freqs[1].abs_pwr = max2;
    self->main_freqs[1].rel_pwr = max2 / total_pwr;
    self->main_freqs[1].freq = self->fft_freqs[imax2];
    self->main_freqs[2].abs_pwr = max3;
    self->main_freqs[2].rel_pwr = max3 / total_pwr;
    self->main_freqs[2].freq = self->fft_freqs[imax3];
    self->main_freqs[3].abs_pwr = max4;
    self->main_freqs[3].rel_pwr = max4 / total_pwr;
    self->main_freqs[3].freq = self->fft_freqs[imax4];
    
    float prev_freq, prev_pow, next_freq, next_pow, pdiff, fdiff;

    for (i = 0; i < MAIN_FREQ_COUNT; i++) {
        prev_freq = self->fft_freqs[imaxes[i] - 1];
        prev_pow = self->samples[imaxes[i] - 1];
        next_freq = self->fft_freqs[imaxes[i] + 1];
        next_pow = self->samples[imaxes[i] + 1];

        if (prev_pow > next_pow) {
            pdiff = prev_pow / self->main_freqs[i].abs_pwr;
            fdiff = -((self->main_freqs[i].freq - prev_freq) / 2) * pdiff;
        } else {
            pdiff = next_pow / self->main_freqs[i].abs_pwr;
            fdiff = ((next_freq - self->main_freqs[i].freq) / 2) * pdiff;
        }

        self->main_freqs[i].freq += fdiff;
        // printf("adjusted freq[%i] by %0.2f\n", i, fdiff);
    }

    // float main_freq = self->freq_res * imax;
    // max *- self->freq_res;
    // printf("RESULT!!! FREQ[%i]: %0.2f, PWR: %0.2f, MIN: %0.2f\n", imax, main_freq, max, min);

    // for (int i = 0; i < MAIN_FREQ_COUNT; i++) {
    //     printf("FREQ[%i] F/AP/RP:     %0.2f / %0.2f / %0.2f\n", i, self->main_freqs[i].freq, self->main_freqs[i].abs_pwr, self->main_freqs[i].rel_pwr);
    //     printf("  FREQ[%i-1] F/AP/RP: %0.2f / %0.2f\n", i, self->fft_freqs[imaxes[i] - 1], self->samples[imaxes[i] - 1], self->samples[imaxes[i] - 1] / total_pwr);
    //     printf("  FREQ[%i+1] F/AP/RP: %0.2f / %0.2f\n", i, self->fft_freqs[imaxes[i] + 1], self->samples[imaxes[i] + 1], self->samples[imaxes[i] + 1] / total_pwr);
    // }
    // printf("\n");
    // printf("max[%i]: %li\n", imax, roundl(max / self->N));
    // printf("min[%i]: %li\n", imin, roundl(min / self->N));

    spectrum_reset(self);
}

spectrum_t *spectrum_create(uint32_t sample_rate, bool auto_compute) {
    spectrum_t *self = malloc(sizeof(spectrum_t));
    // self->samples = malloc(sizeof(kiss_fft_scalar) * SAMPLE_SIZE);
    // self->output = malloc(sizeof(kiss_fft_cpx) * SAMPLE_SIZE)
    self->sample_rate = sample_rate;
    self->auto_compute = auto_compute;

    // freq resolution determins the frequencies of each fft bin and space between them
    self->freq_res = sample_rate / SAMPLE_SIZE;
    for (int i = 0; i < SAMPLE_SIZE; i++) {
        self->fft_freqs[i] = self->freq_res * i;
        // printf("added freq: %f\n", self->fft_freqs[i]);
    }

    self->cfg = kiss_fftr_alloc(SAMPLE_SIZE, false, 0, 0);

    spectrum_reset(self);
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
