
#include "t3/math.h"
#include "t3/core/log.h"
#include <stdarg.h>


#if OS_CAPS(CORE_MATH)

int16_t max16(int16_t a, int16_t b) {
    return a > b ? a : b;
}

int16_t maxu16(uint16_t a, uint16_t b) {
    return a > b ? a : b;
}

int32_t max32(int32_t a, int32_t b) {
    return a > b ? a : b;
}

int32_t maxu32(uint32_t a, uint32_t b) {
    return a > b ? a : b;
}

int16_t min16(int16_t a, int16_t b) {
    return a < b ? a : b;
}

uint16_t minu16(uint16_t a, uint16_t b) {
    return a < b ? a : b;
}

int32_t min32(int32_t a, int32_t b) {
    return a < b ? a : b;
}

uint32_t minu32(uint32_t a, uint32_t b) {
    return a < b ? a : b;
}

uint16_t abs16(int16_t a) {
    return a < 0 ? -a : a;
}

float avgf(int num, ...) {
    va_list valist;
    va_start(valist, num);
    float total = 0;

    for (int i = 0; i < num; i++) {
        total += (float)va_arg(valist, double);
    }

    return total / num;
}

void avg_reset(avg_t *avg) {
    avg->count = 0;
    avg->total = 0;
    avg->value = 0;
}

void avg_add(avg_t *avg, uint32_t count, float total) {
    avg->count += count;
    avg->total += total;
    if (avg->count > 0) {
        avg->value = avg->total / avg->count;
    }
}

#ifndef __STD_MATH_SQRTF
float sqrtf(float x) {
    // TODO: copilot generated this... double check that it works
    if (x < 0) {
        raise_error_msg("sqrtf: negative input");
        return 0.0f;
    }
    float result = x;
    float delta;
    do {
        delta = (result * result - x) / (2 * result);
        result -= delta;
    } while (delta > 0.00001f || delta < -0.00001f);
    return result;
}
#endif


char *avg_print(avg_t *avg) {
    static char str[30];
    if (sprintf(str, "[V=%0.3f, C=%li, T=%0.3f]", avg->value, avg->count, avg->total) > 30) {
        raise_error_msg("avg_print cropped!");
    }
    return str;
}

bool in_rangef_abs(float a, float b, float range_down, float range_up) {
    if (b > 0) {
        return a > b - range_down && a < b + range_up;
    } else if (b < 0) {
        return a > b + b && a < b - b;
    } else {
        return 0;
    }
}

bool in_rangef_rel(float a, float b, float range_down, float range_up) {
    if (b > 0) {
        return a > b - (b * range_down) && a < b + (b * range_up);
    } else if (b < 0) {
        return a > b + (b * range_down) && a < b - (b * range_up);
    } else {
        return 0;
    }
}

int64_t clamp64(int64_t n, int64_t min, int64_t max) {
    if (n < min) {
        return min;
    } else if (n > max) {
        return max;
    } else {
        return n;
    }
}

int32_t clamp32(int32_t n, int32_t min, int32_t max) {
    if (n < min) {
        return min;
    } else if (n > max) {
        return max;
    } else {
        return n;
    }
}

int16_t clamp16(int16_t n, int16_t min, int16_t max) {
    if (n < min) {
        return min;
    } else if (n > max) {
        return max;
    } else {
        return n;
    }
}

int8_t clamp8(int8_t n, int8_t min, int8_t max) {
    if (n < min) {
        return min;
    } else if (n > max) {
        return max;
    } else {
        return n;
    }
}

uint64_t clampu64(uint64_t n, uint64_t min, uint64_t max) {
    if (n < min) {
        return min;
    } else if (n > max) {
        return max;
    } else {
        return n;
    }
}

uint32_t clampu32(uint32_t n, uint32_t min, uint32_t max) {
    if (n < min) {
        return min;
    } else if (n > max) {
        return max;
    } else {
        return n;
    }
}
uint16_t clampu16(uint16_t n, uint16_t min, uint16_t max) {
    if (n < min) {
        return min;
    } else if (n > max) {
        return max;
    } else {
        return n;
    }
}

uint8_t clampu8(uint8_t n, uint8_t min, uint8_t max) {
    if (n < min) {
        return min;
    } else if (n > max) {
        return max;
    } else {
        return n;
    }
}

float clampf(float n, float min, float max) {
    if (n < min) {
        return min;
    } else if (n > max) {
        return max;
    } else {
        return n;
    }
}

double clampd(double n, double min, double max) {
    if (n < min) {
        return min;
    } else if (n > max) {
        return max;
    } else {
        return n;
    }
}

int wrapi(int n, int min, int max) {
    if (n < min) {
        return max;
    } else if (n >= max) {
        return min;
    } else {
        return n;
    }
}

static float __log7f(float in) {
    return logf(1.0F + (in * (LOG7_RATIO_IN - 1))) / LOG7_RATIO_OUT;
}

static float __log6f(float in) {
    return logf(1.0F + (in * (LOG6_RATIO_IN - 1))) / LOG6_RATIO_OUT;
}

static float __log3f(float in) {
    return logf(1.0F + (in * (LOG3_RATIO_IN - 1))) / LOG3_RATIO_OUT;
}

static float __log2f(float in) {
    return logf(1.0F + (in * (LOG2_RATIO_IN - 1))) / LOG2_RATIO_OUT;
}

// 0.9999698965391098
static float __log1f(float in) {
    return logf(1.0F + (in * (LOG1_RATIO_IN - 1))) / LOG1_RATIO_OUT;
}

static float __lin(float in, unsigned char nargs, float *args) {
    float min, max;
    if (nargs > 1) {
        min = args[0];
        max = args[1];
    } else if (nargs > 0) {
        min = 0;
        max = args[0];
    } else {
        min = 0;
        max = 1.0f;
    }

    float r = (in - min);
    r = r / (max - min);
    return r;
}

static float __pass(float in) {
    return in;
}

funcf log7f = __log7f;
funcf log6f = __log6f;
funcf log3f = __log3f;
// funcf func_log2f = __log2f;
funcf log1f = __log1f;

algf_t algf_log7f = {
    .args = NULL,
    .func = __log7f,
    .nargs = 0,
    .vfunc = NULL
};
algf_t algf_log6f = {
    .args = NULL,
    .func = __log6f,
    .nargs = 0,
    .vfunc = NULL
};
algf_t algf_log3f = {
    .args = NULL,
    .func = __log3f,
    .nargs = 0,
    .vfunc = NULL
};
algf_t algf_log2f = {
    .args = NULL,
    .func = __log2f,
    .nargs = 0,
    .vfunc = NULL
};
algf_t algf_log1f = {
    .args = NULL,
    .func = __log1f,
    .nargs = 0,
    .vfunc = NULL
};
algf_t algf_lin = {
    .nargs = 2,
    .args = (float[]){ 0, 1.0f },
    .func = NULL,
    .vfunc = &__lin
};
algf_t algf_pass = {
    .nargs = 0,
    .args = NULL,
    .func = __pass,
    .vfunc = NULL
};



algf_t *algf_create(funcf func) {
    algf_t *self = mem->alloc(sizeof(algf_t));
    algf_init(self, func);
    return self;
}

algf_t *algf_vcreate(vfuncf vfunc, uint8_t nargs, void *args) {
    algf_t *self = mem->alloc(sizeof(algf_t));
    algf_vinit(self, vfunc, nargs, args);
    return self;
}

void algf_init(algf_t *self, funcf func) {
    self->func = func;
    self->vfunc = NULL;
    self->nargs = 0;
    self->args = NULL;
}

void algf_vinit(algf_t *self, vfuncf vfunc, uint8_t nargs, void *args) {
    self->func = NULL;
    self->vfunc = vfunc;
    self->nargs = nargs;
    self->args = args;
}


float algf_calc(algf_t *self, float input) {
    if (self->func != NULL) {
        return self->func(input);
    } else if (self->vfunc != NULL) {
        return self->vfunc(input, self->nargs, self->args);
    } else {
        error(CODE_INVALID_STATE, "algf is not initialized");
        return nanf("NaN");
    }
}

int diff32(int a, int b) {
    return a - b;
}

// int absdiff32(int a, int b) {
//     return abs(a - b);
//     // return a > b ? a - b : b - a;
// }


uint32_t div_u32(uint32_t a, uint32_t b) {
#if HAL_CAPS(DIVIDER)
    return hal_div_u32u32(a, b);
#else
    return a / b;
#endif
}

divmodf_result_t divmodf(float a, float b) {
#if HAL_CAPS(DIVIDER)
    return hal_divmodf(a, b);
#else
    divmodf_result_t result;
    result.quotient = (int)(a / b);
    result.remainder = (a - (b * result.quotient));
    return result;
#endif
}

divmodu32_result_t divmodu32(uint32_t a, uint32_t b) {
#if HAL_CAPS(DIVIDER)
    return hal_divmodu32(a, b);
#else
    divmodu32_result_t result;
    result.quotient = a / b;
    result.remainder = a % b;
    return result;
#endif
}



#endif