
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

float minf(float a, float b) {
    return a < b ? a : b;
}

float maxf(float a, float b) {
    return a > b ? a : b;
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

float clampf01(float n) {
    return clampf(n, 0.0f, 1.0f);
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

static uint32_t __div_u32u32(uint32_t a, uint32_t b) {
    if (b == 0) {
        raise_error_msg("__div_u32u32: division by zero");
        return 0;
    }
    return a / b;
}

static uint64_t __div_u64u64(uint64_t a, uint64_t b) {
    if (b == 0) {
        raise_error_msg("__div_u64u64: division by zero");
        return 0;
    }
    return a / b;
}

static divmodf_result_t __divmodf(float a, float b) {
    divmodf_result_t result;
    result.quotient = (int)(a / b);
    result.remainder = (a - (b * result.quotient));
    return result;
}

static divmodu32_result_t __divmodu32(uint32_t a, uint32_t b) {
    divmodu32_result_t result;
    result.quotient = a / b;
    result.remainder = a % b;
    return result;
}

static divmodu64_result_t __divmodu64(uint64_t a, uint64_t b) {
    divmodu64_result_t result;
    result.quotient = a / b;
    result.remainder = a % b;
    return result;
}

#if HAL_CAPS(DIVIDER)
WEAK uint32_t hal_div_u32u32(uint32_t a, uint32_t b) {
    return __div_u32u32(a, b);
}

WEAK divmodf_result_t hal_divmodf(float a, float b) {
    return __divmodf(a, b);
}

WEAK divmodu32_result_t hal_divmodu32(uint32_t a, uint32_t b) {
    return __divmodu32(a, b);
}
#endif

#if HAL_CAPS(DIVIDER64)
WEAK uint64_t hal_div_u64u64(uint64_t a, uint64_t b) {
    return __div_u64u64(a, b);
}

WEAK divmodu64_result_t hal_divmodu64(uint64_t a, uint64_t b) {
    return __divmodu64(a, b);
}
#endif

uint32_t div_u32(uint32_t a, uint32_t b) {
#if HAL_CAPS(DIVIDER)
    return hal_div_u32u32(a, b);
#else
    return __div_u32u32(a, b);
#endif
}

uint64_t div_u64(uint64_t a, uint64_t b) {
#if HAL_CAPS(DIVIDER64)
    return hal_div_u64u64(a, b);
#else
    return __div_u64u64(a, b);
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

divmodu64_result_t divmodu64(uint64_t a, uint64_t b) {
#if HAL_CAPS(DIVIDER)
    return hal_divmodu64(a, b);
#else
    return __divmodu64(a, b);
#endif
}




code_t primitive_value_change(primitive_value_t *self, primitive_value_t *change_amt, datatype_t datatype, primitive_change_op_t op) {
    if (datatype == DATATYPE_FLOAT32) {
        if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.f32 = self->f32 + change_amt->f32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            return primitive_value_set(self, &(primitive_value_t){.f32 = self->f32 - change_amt->f32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_MUL) {
            return primitive_value_set(self, &(primitive_value_t){.f32 = self->f32 * change_amt->f32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_DIV) {
            if (change_amt->f32 == 0.0f) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: division by zero");
            }
            return primitive_value_set(self, &(primitive_value_t){.f32 = self->f32 / change_amt->f32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.f32 = self->f32 + change_amt->f32}, datatype);
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i", op);
        }
    } else if (datatype == DATATYPE_FLOAT64) {
        if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.f64 = self->f64 + change_amt->f64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            return primitive_value_set(self, &(primitive_value_t){.f64 = self->f64 - change_amt->f64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_MUL) {
            return primitive_value_set(self, &(primitive_value_t){.f64 = self->f64 * change_amt->f64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_DIV) {
            if (change_amt->f64 == 0.0) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: division by zero");
            }
            return primitive_value_set(self, &(primitive_value_t){.f64 = self->f64 / change_amt->f64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.f64 = self->f64 + change_amt->f64}, datatype);
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i", op);
        }
    } else if (datatype == DATATYPE_UINT64) {
        if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.u64 = self->u64 + change_amt->u64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            if (self->u64 < change_amt->u64) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: subtraction would result in negative value");
            }
            return primitive_value_set(self, &(primitive_value_t){.u64 = self->u64 - change_amt->u64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_MUL) {
            return primitive_value_set(self, &(primitive_value_t){.u64 = self->u64 * change_amt->u64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_DIV) {
            if (change_amt->u64 == 0) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: division by zero");
            }
            return primitive_value_set(self, &(primitive_value_t){.u64 = self->u64 / change_amt->u64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.u64 = self->u64 + change_amt->u64}, datatype);
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i", op);
        }
    } else if (datatype == DATATYPE_UINT32) {
        if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.u32 = self->u32 + change_amt->u32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            if (self->u32 < change_amt->u32) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: subtraction would result in negative value");
            }
            return primitive_value_set(self, &(primitive_value_t){.u32 = self->u32 - change_amt->u32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_MUL) {
            return primitive_value_set(self, &(primitive_value_t){.u32 = self->u32 * change_amt->u32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_DIV) {
            if (change_amt->u32 == 0) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: division by zero");
            }
            return primitive_value_set(self, &(primitive_value_t){.u32 = self->u32 / change_amt->u32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.u32 = self->u32 + change_amt->u32}, datatype);
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i", op);
        }
    } else if (datatype == DATATYPE_UINT16) {
        if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.u16 = self->u16 + change_amt->u16}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            if (self->u16 < change_amt->u16) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: subtraction would result in negative value");
            }
            return primitive_value_set(self, &(primitive_value_t){.u16 = self->u16 - change_amt->u16}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_MUL) {
            return primitive_value_set(self, &(primitive_value_t){.u16 = self->u16 * change_amt->u16}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_DIV) {
            if (change_amt->u16 == 0) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: division by zero");
            }
            return primitive_value_set(self, &(primitive_value_t){.u16 = self->u16 / change_amt->u16}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.u16 = self->u16 + change_amt->u16}, datatype);
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i", op);
        }
    } else if (datatype == DATATYPE_UINT8) {
        if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.u8 = self->u8 + change_amt->u8}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            if (self->u8 < change_amt->u8) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: subtraction would result in negative value");
            }
            return primitive_value_set(self, &(primitive_value_t){.u8 = self->u8 - change_amt->u8}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_MUL) {
            return primitive_value_set(self, &(primitive_value_t){.u8 = self->u8 * change_amt->u8}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_DIV) {
            if (change_amt->u8 == 0) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: division by zero");
            }
            return primitive_value_set(self, &(primitive_value_t){.u8 = self->u8 / change_amt->u8}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.u8 = self->u8 + change_amt->u8}, datatype);
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i", op);
        }
    } else if (datatype == DATATYPE_INT64) {
        if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.i64 = self->i64 + change_amt->i64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            return primitive_value_set(self, &(primitive_value_t){.i64 = self->i64 - change_amt->i64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_MUL) {
            return primitive_value_set(self, &(primitive_value_t){.i64 = self->i64 * change_amt->i64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_DIV) {
            if (change_amt->i64 == 0) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: division by zero");
            }
            return primitive_value_set(self, &(primitive_value_t){.i64 = self->i64 / change_amt->i64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.i64 = self->i64 + change_amt->i64}, datatype);
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i", op);
        }
    } else if (datatype == DATATYPE_INT32) {
        if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.i32 = self->i32 + change_amt->i32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            return primitive_value_set(self, &(primitive_value_t){.i32 = self->i32 - change_amt->i32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_MUL) {
            return primitive_value_set(self, &(primitive_value_t){.i32 = self->i32 * change_amt->i32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_DIV) {
            if (change_amt->i32 == 0) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: division by zero");
            }
            return primitive_value_set(self, &(primitive_value_t){.i32 = self->i32 / change_amt->i32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.i32 = self->i32 + change_amt->i32}, datatype);
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i", op);
        }
    } else if (datatype == DATATYPE_INT16) {
        if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.i16 = self->i16 + change_amt->i16}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            return primitive_value_set(self, &(primitive_value_t){.i16 = self->i16 - change_amt->i16}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_MUL) {
            return primitive_value_set(self, &(primitive_value_t){.i16 = self->i16 * change_amt->i16}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_DIV) {
            if (change_amt->i16 == 0) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: division by zero");
            }
            return primitive_value_set(self, &(primitive_value_t){.i16 = self->i16 / change_amt->i16}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.i16 = self->i16 + change_amt->i16}, datatype);
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i", op);
        }
    } else if (datatype == DATATYPE_INT8) {
        if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.i8 = self->i8 + change_amt->i8}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            return primitive_value_set(self, &(primitive_value_t){.i8 = self->i8 - change_amt->i8}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_MUL) {
            return primitive_value_set(self, &(primitive_value_t){.i8 = self->i8 * change_amt->i8}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_DIV) {
            if (change_amt->i8 == 0) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: division by zero");
            }
            return primitive_value_set(self, &(primitive_value_t){.i8 = self->i8 / change_amt->i8}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.i8 = self->i8 + change_amt->i8}, datatype);
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i", op);
        }
    } else if (datatype == DATATYPE_BOOL) {
        if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.bit = change_amt->bit}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_ADD || op == PRIMITIVE_CHANGE_OP_SUB || 
            op == PRIMITIVE_CHANGE_OP_MUL || op == PRIMITIVE_CHANGE_OP_DIV) {
            // any math operation on a boolean is only valid if the change amount is non-zero
            if (change_amt->bit > 0) {
                return primitive_value_set(self, &(primitive_value_t){.bit = !self->bit}, datatype);
            }
        } else if (op == PRIMITIVE_CHANGE_OP_MUL || op == PRIMITIVE_CHANGE_OP_DIV) {
            return error(CODE_INVALID_TYPE, "primitive_value_change: boolean type does not support arithmetic operations");
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i for boolean type", op);
        }
    } else if (datatype == DATATYPE_OPT) {
        // opt_t has three states: NULL, TRUE, FALSE, so we will treat add/subtract as 
        // toggling through these states in a circular manner:
        // ADD: NULL -> TRUE -> FALSE -> NULL
        // SUB: NULL -> FALSE -> TRUE -> NULL
        if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, change_amt, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_ADD) {
            // TODO: take into account change_amt? i.e. it could be 0-2 to indicate how many steps to change
            if (has_all_flags(self->opt, OPT_MASK_NULL)) {
                // NULL moves to TRUE
                primitive_value_t new_value = {.opt = self->opt};
                set_flags(new_value.opt, OPT_MASK_VALUE, true);
                set_flags(new_value.opt, OPT_MASK_NULL, false);
                return primitive_value_set(self, &new_value, datatype);
            } else if (has_all_flags(self->opt, OPT_MASK_VALUE)) {
                // TRUE moves to FALSE
                primitive_value_t new_value = {.opt = self->opt};
                set_flags(new_value.opt, OPT_MASK_VALUE, false);
                return primitive_value_set(self, &new_value, datatype);
            } else { // if (!has_all_flags(self->opt, OPT_MASK_VALUE)) {
                // FALSE moves to NULL
                primitive_value_t new_value = {.opt = self->opt};
                set_flags(new_value.opt, OPT_MASK_VALUE, false);
                set_flags(new_value.opt, OPT_MASK_NULL, true);
                return primitive_value_set(self, &new_value, datatype);
            }
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            // TODO: take into account change_amt? i.e. it could be 0-2 to indicate how many steps to change
            if (has_all_flags(self->opt, OPT_MASK_NULL)) {
                // NULL moves to FALSE
                primitive_value_t new_value = {.opt = self->opt};
                set_flags(new_value.opt, OPT_MASK_VALUE, false);
                set_flags(new_value.opt, OPT_MASK_NULL, false);
                return primitive_value_set(self, &new_value, datatype);
            } else if (!has_all_flags(self->opt, OPT_MASK_VALUE)) {
                // FALSE moves to TRUE
                primitive_value_t new_value = {.opt = self->opt};
                set_flags(new_value.opt, OPT_MASK_VALUE, true);
                return primitive_value_set(self, &new_value, datatype);
            } else { // if (has_all_flags(self->opt, OPT_MASK_VALUE)) {
                // TRUE moves to NULL
                primitive_value_t new_value = {.opt = self->opt};
                set_flags(new_value.opt, OPT_MASK_VALUE, false);
                set_flags(new_value.opt, OPT_MASK_NULL, true);
                return primitive_value_set(self, &new_value, datatype);
            }
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i for option type", op);
        }
    } else if (datatype_is_str(datatype)) {
        if (op == PRIMITIVE_CHANGE_OP_SET) {
            // for strings, we just set the value to the new string
            return primitive_value_set(self, change_amt, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_ADD) {
            // for strings, we concatenate the new string
            // TODO: lots of checking here, we should probably have a str_concat function that handles this
            // probable shouldn't assume the current str value has enough space for the new string
            // so we should probably allocate a new string with enough space for both
            // and if either original string is allocated, we probably need to free it after concatenation
            self->str = strcat(self->str, change_amt->str);
            return CODE_SUCCESS;
        } else if (op == PRIMITIVE_CHANGE_OP_SUB || op == PRIMITIVE_CHANGE_OP_MUL || 
                op == PRIMITIVE_CHANGE_OP_DIV) {
            // TODO: support string subtraction?
            return error(CODE_INVALID_TYPE, "primitive_value_change: string type does not support arithmetic operations");
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i for string type", op);
        }
    } else if (datatype_is_ptr(datatype)) {
        if (op == PRIMITIVE_CHANGE_OP_SET) {
            // for pointers, we just set the value to the new pointer
            return primitive_value_set(self, change_amt, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.ptr = self->ptr + change_amt->u32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            return primitive_value_set(self, &(primitive_value_t){.ptr = self->ptr - change_amt->u32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_ADD || op == PRIMITIVE_CHANGE_OP_SUB || 
                op == PRIMITIVE_CHANGE_OP_MUL || op == PRIMITIVE_CHANGE_OP_DIV) {
            return error(CODE_INVALID_TYPE, "primitive_value_change: pointer type does not support arithmetic operations");
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i for pointer type", op);
        }
    } else {
        return error(CODE_INVALID_TYPE, "primitive_value_change: datatype %d is not supported for op: %d", datatype, op);
    }

    return CODE_UNHANDLED;
}

code_t primitive_value_set(primitive_value_t *self, primitive_value_t *new_value, datatype_t datatype) {
    if (datatype == DATATYPE_FLOAT32) {
        self->f32 = new_value->f32;
    } else if (datatype == DATATYPE_FLOAT64) {
        self->f64 = new_value->f64;
    } else if (datatype == DATATYPE_UINT64) {
        self->u64 = new_value->u64;
    } else if (datatype == DATATYPE_UINT32) {
        self->u32 = new_value->u32;
    } else if (datatype == DATATYPE_UINT16) {
        self->u16 = new_value->u16;
    } else if (datatype == DATATYPE_UINT8) {
        self->u8 = new_value->u8;
    } else if (datatype == DATATYPE_INT64) {
        self->i64 = new_value->i64;
    } else if (datatype == DATATYPE_INT32) {
        self->i32 = new_value->i32;
    } else if (datatype == DATATYPE_INT16) {
        self->i16 = new_value->i16;
    } else if (datatype == DATATYPE_INT8) {
        self->i8 = new_value->i8;
    } else if (datatype == DATATYPE_OPT) {
        self->opt = new_value->opt;
    } else if (datatype == DATATYPE_BOOL) {
        self->bit = new_value->bit;
    } else if (datatype == DATATYPE_OPT) {
        self->opt = new_value->opt;
    } else if (datatype_is_str(datatype)) {
        self->str = new_value->str;
    } else if (datatype_is_ptr(datatype)) {
        self->ptr = new_value->ptr;
    } else {
        return error(CODE_INVALID_TYPE, "primitive_value_set: datatype is not supported for set operation: %i", datatype);
    }

    return CODE_SUCCESS;
}

code_t primitive_value_clamp(primitive_value_t *self, primitive_range_t *range, datatype_t datatype) {
    if (datatype == DATATYPE_FLOAT32) {
        self->f32 = clampf(self->f32, range->min.f32, range->max.f32);
    } else if (datatype == DATATYPE_FLOAT64) {
        self->f64 = clampd(self->f64, range->min.f64, range->max.f64);
    } else if (datatype == DATATYPE_UINT64) {
        self->u64 = clampu64(self->u64, range->min.u64, range->max.u64);
    } else if (datatype == DATATYPE_UINT32) {
        self->u32 = clampu32(self->u32, range->min.u32, range->max.u32);
    } else if (datatype == DATATYPE_UINT16) {
        self->u16 = clampu16(self->u16, range->min.u16, range->max.u16);
    } else if (datatype == DATATYPE_UINT8) {
        self->u8 = clampu8(self->u8, range->min.u8, range->max.u8);
    } else if (datatype == DATATYPE_INT64) {
        self->i64 = clamp64(self->i64, range->min.i64, range->max.i64);
    } else if (datatype == DATATYPE_INT32) {
        self->i32 = clamp32(self->i32, range->min.i32, range->max.i32);
    } else if (datatype == DATATYPE_INT16) {
        self->i16 = clamp16(self->i16, range->min.i16, range->max.i16);
    } else if (datatype == DATATYPE_INT8) {
        self->i8 = clamp8(self->i8, range->min.i8, range->max.i8);
    } else {
        return error(CODE_INVALID_TYPE, "primitive_value_clamp: datatype is not supported for clamp operation: %i", datatype);
    }
    return CODE_SUCCESS;
}


float primitive_value_lerp(primitive_value_t *start, primitive_value_t *end, primitive_value_t *value, datatype_t datatype) {
    if (datatype == DATATYPE_FLOAT32) {
        float a = start->f32;
        float b = end->f32;
        float t = value->f32;
        return a + t * (b - a);
    } if (datatype == DATATYPE_FLOAT64) {
        double a = start->f32;
        double b = end->f32;
        double t = value->f32;
        return a + t * (b - a);
    } else if (datatype == DATATYPE_INT32) {
        int32_t a = start->i32;
        int32_t b = end->i32;
        int32_t t = value->i32;
        return a + t * (b - a);
    } else if (datatype == DATATYPE_UINT32) {
        uint32_t a = start->u32;
        uint32_t b = end->u32;
        uint32_t t = value->u32;
        return a + t * (b - a);
    } else if (datatype == DATATYPE_INT64) {
        int64_t a = start->i64;
        int64_t b = end->i64;
        int64_t t = value->i64;
        return a + t * (b - a);
    } else if (datatype == DATATYPE_UINT64) {
        uint64_t a = start->u64;
        uint64_t b = end->u64;
        uint64_t t = value->u64;
        return a + t * (b - a);
    } else if (datatype == DATATYPE_INT16) {
        int16_t a = start->i16;
        int16_t b = end->i16;
        int16_t t = value->i16;
        return a + t * (b - a);
    } else if (datatype == DATATYPE_UINT16) {
        uint16_t a = start->u16;
        uint16_t b = end->u16;
        uint16_t t = value->u16;
        return a + t * (b - a);
    } else if (datatype == DATATYPE_INT8) {
        int8_t a = start->i8;
        int8_t b = end->i8;
        int8_t t = value->i8;
        return a + t * (b - a);
    } else if (datatype == DATATYPE_UINT8) {
        uint8_t a = start->u8;
        uint8_t b = end->u8;
        uint8_t t = value->u8;
        return a + t * (b - a);
    } else {
        error(CODE_INVALID_DATATYPE, "primitive_value_lerp: unsupported datatype %i", datatype);
        return 0.0f; // or some other default value
    }
}

float primitive_value_range_format(primitive_value_t *value, primitive_range_t *range, 
    datatype_t datatype, range_format_style_t style, char *buf, size_t buf_len) {
    double total_range = 0;
    double value_range = 0;
    uint8_t prec_len = buf_len / 2;
    
    if (datatype == DATATYPE_FLOAT32) {
        total_range = range->max.f32 - range->min.f32;
        value_range = value->f32 - range->min.f32;
    } else if (datatype == DATATYPE_FLOAT64) {
        total_range = range->max.f64 - range->min.f64;
        value_range = value->f64 - range->min.f64;
    } else if (datatype == DATATYPE_INT32) {
        total_range = range->max.i32 - range->min.i32;
        value_range = value->i32 - range->min.i32;
    } else if (datatype == DATATYPE_UINT32) {
        total_range = range->max.u32 - range->min.u32;
        value_range = value->u32 - range->min.u32;
    } else if (datatype == DATATYPE_INT64) {
        total_range = range->max.i64 - range->min.i64;
        value_range = value->i64 - range->min.i64;
    } else if (datatype == DATATYPE_UINT64) {
        total_range = range->max.u64 - range->min.u64;
        value_range = value->u64 - range->min.u64;
    } else if (datatype == DATATYPE_INT16) {
        total_range = range->max.i16 - range->min.i16;
        value_range = value->i16 - range->min.i16;
    } else if (datatype == DATATYPE_UINT16) {
        total_range = range->max.u16 - range->min.u16;
        value_range = value->u16 - range->min.u16;
    } else if (datatype == DATATYPE_INT8) {
        total_range = range->max.i8 - range->min.i8;
        value_range = value->i8 - range->min.i8;
    } else if (datatype == DATATYPE_UINT8) {
        total_range = range->max.u8 - range->min.u8;
        value_range = value->u8 - range->min.u8;
    } else {
        error(CODE_INVALID_DATATYPE, "primitive_value_range_format: unsupported datatype %i", datatype);
        return 0.0f; // or some other default value
    }

    double pct = value_range / total_range;

    switch (style) {
        case RANGE_FORMAT_BASE_10:
            return snprintf(buf, buf_len, "%d", value->i64);
        case RANGE_FORMAT_BASE_10_PCT:
            return snprintf(buf, buf_len, "%d%%", (uint8_t)(pct * 100));
        case RANGE_FORMAT_DECIMAL:
            return snprintf(buf, buf_len, "%*.*f", prec_len, prec_len, pct);
        case RANGE_FORMAT_DECIMAL_PCT:
            return snprintf(buf, buf_len, "%4.2f%%", prec_len, prec_len - 1, pct * 100);
        default:
            return 0;
    }
}


#endif