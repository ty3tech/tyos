#pragma once

#include "t3/core.h"
#include "t3/math.h"
#include "lib"


typedef struct {
    float t; // sample time
    float m; // sample magnitude
    uint32_t n; // sample number
} sample_t;

typedef struct {
    double start;
    uint32_t N;
    // complex_t *samples;
    float *samples;
    float sample_rate;
    // float *frequencies;
    // complex_t *plot;
    complex_t _tmp[1];
} spectrum_t;

spectrum_t *spectrum_create(uint32_t sample_rate);
void spectrum_capture_sample(spectrum_t *self, float v);
