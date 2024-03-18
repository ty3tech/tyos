#pragma once

#include "t3/core.h"

#ifndef PI
# define PI	3.14159265358979323846264338327950288
#endif



typedef struct {
    float re; 
    float im;
} complex_t;

typedef struct {
    float total;
    uint32_t count;
    float value;
} avg_t;

typedef struct {
    int quotient;
    float remainder;
} divmodf_result_t;

void fft(complex_t *v, int n, complex_t *tmp);
void ifft(complex_t *v, int n, complex_t *tmp);

// bool is_nanf(float v) {
//     return v == nanf("");
// }

void avg_reset(avg_t *avg);
void avg_add(avg_t *avg, uint32_t count, float total);
char *avg_print(avg_t *avg);

bool in_rangef_abs(float a, float b, float range_down, float range_up);
bool in_rangef_rel(float a, float b, float range_down, float range_up);

divmodf_result_t divmodf(float a, float b);
