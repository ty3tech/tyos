#include "t3/spectrum.h"


#define AMPLITUDE 1.0
#define SAMPLE_SIZE 2000



static void spectrum_reset(spectrum_t *self) {
    self->N = 0;
    self->start = (double)time_us_64();
}

static void spectrum_compute(spectrum_t *self) {
    float max_freq = (float)self->sample_rate / 2;
    float bucket_width = max_freq / self->N;
    printf("calculating spectrum, max_freq=%f, bucket_width=%f\n", max_freq, bucket_width);
    fft(self->samples, self->N, self->_tmp);
    
    int i, imin, imax;
    float max = -MAXFLOAT;
    float min = MAXFLOAT;
    for (i = 0; i < self->N; i++) {
        if (self->samples[i].re > max && self->samples[i].re != INFINITY) {
            max = self->samples[i].re;
            imax = i;
        } else if (self->samples[i].re < min && self->samples[i].re != -INFINITY) {
            min = self->samples[i].re;
            imin = i;
        }
    }
    printf("max[%i]: %li\n", imax, roundl(max / self->N));
    printf("min[%i]: %li\n", imin, roundl(min / self->N));


    spectrum_reset(self);
}

spectrum_t *spectrum_create(uint32_t sample_rate) {
    spectrum_t *self = malloc(sizeof(spectrum_t));
    self->samples = malloc(sizeof(complex_t) * SAMPLE_SIZE);
    self->sample_rate = sample_rate;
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

    if (self->N >= SAMPLE_SIZE) {
        spectrum_compute(self);
    }
}
