#ifdef T3_MOD_CORE_MATH

#pragma once

#include "t3/core.h"
#include "t3/hal/math.h"

#ifndef PI
# define PI	3.14159265358979323846264338327950288
#endif

#define LOG7_RATIO_IN 1096.0
#define LOG7_RATIO_OUT 7.0


typedef float(*funcf)(float input);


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
    float x;
    float y;
} vector2_t;

#ifdef T3_MOD_CORE_PLOT
typedef struct {
    float x;
    float y;
    float f;
} plot_pt_t;

typedef struct {
    plot_pt_t *pts;
    vector2_t xrange;
    vector2_t yrange;
    vector2_t *xconstraint;
    vector2_t *yconstraint;
    uint8_t size;
} plot_t;
#endif

typedef struct {
    funcf func;
    uint8_t nargs;
    float *args;
} algf_t;


void fft(complex_t *v, int n, complex_t *tmp);
void ifft(complex_t *v, int n, complex_t *tmp);

// bool is_nanf(float v) {
//     return v == nanf("");
// }

float avgf(int num, ...);
void avg_reset(avg_t *avg);
void avg_add(avg_t *avg, uint32_t count, float total);
char *avg_print(avg_t *avg);

bool in_rangef_abs(float a, float b, float range_down, float range_up);
bool in_rangef_rel(float a, float b, float range_down, float range_up);

float clampf(float n, float min, float max);
// float log7f(float in);

algf_t *algf_create(funcf func, uint8_t nargs, ...);
float algf_calc(algf_t *self, float input);

//**** PLOT ****//
plot_t *plot_create(uint8_t size, plot_pt_t *pts, vector2_t *xconstraint, vector2_t *yconstraint);
plot_t *plot_init(plot_t *self, uint8_t size, plot_pt_t *pts, vector2_t *xconstraint, vector2_t *yconstraint);
void plot_create_pt(plot_t *self, float x, float y, float f);
void plot_add_pt(plot_t *self, plot_pt_t pt);
void plot_add_pts(plot_t *self, uint8_t len, plot_pt_t pts[]);
void plot_calc_range(plot_t *self);
void plot_clear(plot_t *self);
float plot_get_value(plot_t *self, float x);
void plot_dispose(plot_t **plot);

extern uint32_t div_u32u32(uint32_t a, uint32_t b);

divmodf_result_t divmodf(float a, float b);
divmodu32_result_t divmodu32(uint32_t a, uint32_t b);

extern funcf log7f;

#endif