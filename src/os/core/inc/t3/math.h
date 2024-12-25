
#pragma once

#include "t3/core.h"
#include "t3/hal/math.h"
#include <math.h>

#if OS_CAPS(CORE_MATH)

#ifndef PI
# define PI	3.14159265358979323846264338327950288
#endif

#define LOG7_RATIO_IN 1096.0
#define LOG7_RATIO_OUT 7.0

#define absdiff32(a, b) abs(a - b)


typedef float(*funcf)(float input);
typedef float(*vfuncf)(float input, unsigned char nargs, float *args);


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
    funcf func;
    vfuncf vfunc;
    uint8_t nargs;
    float *args;
} algf_t;


void fft(complex_t *v, int n, complex_t *tmp);
void ifft(complex_t *v, int n, complex_t *tmp);

// bool is_nanf(float v) {
//     return v == nanf("");
// }

int16_t min16(int16_t a, int16_t b);
uint16_t minu16(uint16_t a, uint16_t b);
int32_t min32(int32_t a, int32_t b);
uint32_t minu32(uint32_t a, uint32_t b);
int16_t max16(int16_t a, int16_t b);
int16_t maxu16(uint16_t a, uint16_t b);
int32_t max32(int32_t a, int32_t b);
int32_t maxu32(uint32_t a, uint32_t b);

uint16_t abs16(int16_t a);

float avgf(int num, ...);
void avg_reset(avg_t *avg);
void avg_add(avg_t *avg, uint32_t count, float total);
char *avg_print(avg_t *avg);
int diff32(int a, int b);
// int absdiff32(int a, int b);

bool in_rangef_abs(float a, float b, float range_down, float range_up);
bool in_rangef_rel(float a, float b, float range_down, float range_up);

unsigned int clampu32(unsigned int n, unsigned int min, unsigned int max);
float clampf(float n, float min, float max);
// float log7f(float in);
int wrapi(int n, int min, int max);

algf_t *algf_create(funcf func);
algf_t *algf_vcreate(vfuncf vfunc, uint8_t nargs, void *args);
void algf_init(algf_t *self, funcf func);
void algf_vinit(algf_t *self, vfuncf vfunc, uint8_t nargs, void *args);
float algf_calc(algf_t *self, float input);


extern uint32_t div_u32u32(uint32_t a, uint32_t b);

divmodf_result_t divmodf(float a, float b);
divmodu32_result_t divmodu32(uint32_t a, uint32_t b);

extern funcf log7f;
extern algf_t algf_log7f;
extern algf_t algf_lin;


#else

#define clampu32(n, min, max) ((n) < (min) ? (min) : ((n) > (max) ? (max) : (n)))
#define maxu32(a, b) ((a) > (b) ? (a) : (b))
#define minu32(a, b) ((a) < (b) ? (a) : (b))
#define max32(a, b) ((a) > (b) ? (a) : (b))
#define min32(a, b) ((a) < (b) ? (a) : (b))
#define maxu16(a, b) ((a) > (b) ? (a) : (b))
#define minu16(a, b) ((a) < (b) ? (a) : (b))
#define max16(a, b) ((a) > (b) ? (a) : (b))
#define min16(a, b) ((a) < (b) ? (a) : (b))
#define abs16(a) ((a) < 0 ? -(a) : (a))
#define diff32(a, b) ((a) - (b))
#define divmodf(a, b) ((divmodf_result_t){ .quotient = (a) / (b), .remainder = fmodf(a, b) })
#define divmodu32(a, b) ((divmodu32_result_t){ .quotient = (a) / (b), .remainder = (a) % (b) })
#define div_u32u32(a, b) ((a) / (b))

#define wrapi(n, min, max) ((n) < (min) ? (max) : ((n) > (max) ? (min) : (n)))

#endif