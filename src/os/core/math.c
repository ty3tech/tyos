#ifdef T3_MOD_CORE_MATH

#include "t3/math.h"
#include <stdarg.h>

float avgf(int num, ...) {
    va_list valist;
    va_start(valist, num);
    float total = 0;

    for (uint32_t i = 0; i < num; i++) {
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

char *avg_print(avg_t *avg) {
    static char str[30];
    if (sprintf(str, "[V=%0.3f, C=%i, T=%0.3f]", avg->value, avg->count, avg->total) > 30) {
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

float clampf(float n, float min, float max) {
    if (n < min) {
        return min;
    } else if (n > max) {
        return max;
    } else {
        return n;
    }
}

float __log7f(float in) {
    return logf(in * LOG7_RATIO_IN) / LOG7_RATIO_OUT;
}

funcf log7f = &__log7f;

float algf_calc(algf_t *self, float input) {
    return self->func(input);
}

algf_t *algf_create(funcf func, uint8_t nargs, ...) {
    algf_t *self = talloc(sizeof(algf_t));
    self->func = func;
    self->nargs = nargs;

    if (nargs > 0) {
        self->args = talloc(sizeof(float) * nargs);
        va_list valist;
        va_start(valist, nargs);
        for (uint8_t i = 0; i < nargs; i++) {
            self->args[i] = (float)va_arg(valist, double);
        }
    } else {
        self->args = NULL;
    }

    return self;
}

#if !HAL_CAPS_DIVIDER
uint32_t div_u32u32(uint32_t a, uint32_t b) {
    return a / b;
}
#endif

divmodf_result_t divmodf(float a, float b) {
#ifdef HAL_CAPS_DIVIDER
    return hal_divmodf(a, b);
#else
    divmodf_result_t result;
    result.quotient = (int)(a / b);
    result.remainder = (a - (b * result.quotient));
    return result;
#endif
}

divmodu32_result_t divmodu32(uint32_t a, uint32_t b) {
#ifdef HAL_CAPS_DIVIDER
    return hal_divmodu32(a, b);
#else
    divmodu32_result_t result;
    result.quotient = a / b;
    result.remainder = a % b;
    return result;
#endif
}

#endif