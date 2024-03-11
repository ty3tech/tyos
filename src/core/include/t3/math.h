#pragma once

#include "t3/core.h"
#include <math.h>

#ifndef PI
# define PI	3.14159265358979323846264338327950288
#endif



typedef struct {
    float re; 
    float im;
} complex_t;


void fft(complex_t *v, int n, complex_t *tmp);
void ifft(complex_t *v, int n, complex_t *tmp);

// bool is_nanf(float v) {
//     return v == nanf("");
// }