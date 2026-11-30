
#pragma once

#include "t3/core.h"
#include "t3/hal/math.h"
#include <math.h>

#ifndef MIN
#define MIN(_a, _b) (_a > _b ? _b : _a)
#endif
#ifndef MAX
#define MAX(_a, _b) (_a < _b ? _b : _a)
#endif

#if OS_CAPS(CORE_MATH)

#ifndef PI
# define PI	3.14159265358979323846264338327950288
#endif

#define LOG7_RATIO_IN 1096.0F
#define LOG7_RATIO_OUT 7.0F
#define LOG6_RATIO_IN 403.4F
#define LOG6_RATIO_OUT 6.0F
#define LOG3_RATIO_IN 20.0855F
#define LOG3_RATIO_OUT 3.0F
#define LOG2_RATIO_IN 7.389F
#define LOG2_RATIO_OUT 2.0F
#define LOG1_RATIO_IN 2.7182F
#define LOG1_RATIO_OUT 1.0F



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


typedef enum {
    RANGE_FORMAT_BASE_10,
    RANGE_FORMAT_BASE_10_PCT,
    RANGE_FORMAT_DECIMAL,
    RANGE_FORMAT_DECIMAL_PCT,
} range_format_style_t;

typedef enum {
    ANCHOR_MASK_NONE = 0b000000,
    ANCHOR_MASK_HORIZONTAL_LEFT = 0b000001,
    ANCHOR_MASK_HORIZONTAL_CENTER = 0b000010,
    ANCHOR_MASK_HORIZONTAL_RIGHT = 0b000100,
    ANCHOR_MASK_VERTICAL_TOP = 0b001000,
    ANCHOR_MASK_VERTICAL_MIDDLE = 0b010000,
    ANCHOR_MASK_VERTICAL_BOTTOM = 0b100000,
} anchor_mask_t;

typedef enum {
    ANCHOR_TOP_LEFT = ANCHOR_MASK_VERTICAL_TOP | ANCHOR_MASK_HORIZONTAL_LEFT,
    ANCHOR_TOP_CENTER = ANCHOR_MASK_VERTICAL_TOP | ANCHOR_MASK_HORIZONTAL_CENTER,
    ANCHOR_TOP_RIGHT = ANCHOR_MASK_VERTICAL_TOP | ANCHOR_MASK_HORIZONTAL_RIGHT,
    ANCHOR_MIDDLE_LEFT = ANCHOR_MASK_VERTICAL_MIDDLE | ANCHOR_MASK_HORIZONTAL_LEFT,
    ANCHOR_MIDDLE_CENTER = ANCHOR_MASK_VERTICAL_MIDDLE | ANCHOR_MASK_HORIZONTAL_CENTER,
    ANCHOR_MIDDLE_RIGHT = ANCHOR_MASK_VERTICAL_MIDDLE | ANCHOR_MASK_HORIZONTAL_RIGHT,
    ANCHOR_BOTTOM_LEFT = ANCHOR_MASK_VERTICAL_BOTTOM | ANCHOR_MASK_HORIZONTAL_LEFT,
    ANCHOR_BOTTOM_CENTER = ANCHOR_MASK_VERTICAL_BOTTOM | ANCHOR_MASK_HORIZONTAL_CENTER,
    ANCHOR_BOTTOM_RIGHT = ANCHOR_MASK_VERTICAL_BOTTOM | ANCHOR_MASK_HORIZONTAL_RIGHT,
    ANCHOR_FILL = ANCHOR_MASK_VERTICAL_TOP | ANCHOR_MASK_HORIZONTAL_LEFT | ANCHOR_MASK_VERTICAL_BOTTOM | ANCHOR_MASK_HORIZONTAL_RIGHT,
} anchor_t;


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
float minf(float a, float b);
float maxf(float a, float b);

#ifndef __STD_MATH_SQRTF
float sqrtf(float x);
#endif

uint16_t abs16(int16_t a);

float avgf(int num, ...);
void avg_reset(avg_t *avg);
void avg_add(avg_t *avg, uint32_t count, float total);
char *avg_print(avg_t *avg);
int diff32(int a, int b);
// int absdiff32(int a, int b);

bool in_rangef_abs(float a, float b, float range_down, float range_up);
bool in_rangef_rel(float a, float b, float range_down, float range_up);

int64_t clamp64(int64_t n, int64_t min, int64_t max);
int32_t clamp32(int32_t n, int32_t min, int32_t max);
int16_t clamp16(int16_t n, int16_t min, int16_t max);
int8_t clamp8(int8_t n, int8_t min, int8_t max);
uint64_t clampu64(uint64_t n, uint64_t min, uint64_t max);
uint32_t clampu32(uint32_t n, uint32_t min, uint32_t max);
uint16_t clampu16(uint16_t n, uint16_t min, uint16_t max);
uint8_t clampu8(uint8_t n, uint8_t min, uint8_t max);
float clampf(float n, float min, float max);
float clampf01(float n);
double clampd(double n, double min, double max);

// float log7f(float in);
int wrapi(int n, int min, int max);

algf_t *algf_create(funcf func);
algf_t *algf_vcreate(vfuncf vfunc, uint8_t nargs, void *args);
void algf_init(algf_t *self, funcf func);
void algf_vinit(algf_t *self, vfuncf vfunc, uint8_t nargs, void *args);
float algf_calc(algf_t *self, float input);


extern uint32_t div_u32(uint32_t a, uint32_t b);
extern uint64_t div_u64(uint64_t a, uint64_t b);

extern divmodf_result_t divmodf(float a, float b);
extern divmodu32_result_t divmodu32(uint32_t a, uint32_t b);
extern divmodu64_result_t divmodu64(uint64_t a, uint64_t b);

extern funcf log7f;
extern funcf log6f;
extern funcf log3f;
// extern funcf log2f;
extern funcf log1f;
extern algf_t algf_log7f;
extern algf_t algf_log6f;
extern algf_t algf_log3f;
extern algf_t algf_log2f;
extern algf_t algf_log1f;
extern algf_t algf_lin;
extern algf_t algf_pass;



code_t primitive_value_change(primitive_value_t *self, primitive_value_t *change_amt, datatype_t datatype, primitive_change_op_t op);
code_t primitive_value_set(primitive_value_t *self, primitive_value_t *new_value, datatype_t datatype);
code_t primitive_value_clamp(primitive_value_t *self, primitive_range_t *range, datatype_t datatype);
float primitive_value_lerp(primitive_value_t *start, primitive_value_t *end, primitive_value_t *value, datatype_t datatype);
float primitive_value_range_format(primitive_value_t *value, primitive_range_t *range, 
    datatype_t datatype, range_format_style_t style, char *buf, size_t buf_len);



#else

#define clampu32(n, min, max) ((n) < (min) ? (min) : ((n) > (max) ? (max) : (n)))
#define clamp32(n, min, max) ((n) < (min) ? (min) : ((n) > (max) ? (max) : (n)))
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
#define div_u32(a, b) ((a) / (b))

#define wrapi(n, min, max) ((n) < (min) ? (max) : ((n) > (max) ? (min) : (n)))

#endif