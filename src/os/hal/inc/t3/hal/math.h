#pragma once

#include "t3/hal/core.h"




typedef struct {
    int quotient;
    float remainder;
} divmodf_result_t;

typedef struct {
    unsigned int quotient;
    unsigned int remainder;
} divmodu32_result_t;

#if HAL_CAPS(DIVIDER)

uint32_t hal_div_u32u32(uint32_t a, uint32_t b);

extern divmodf_result_t hal_divmodf(float a, float b);
extern divmodu32_result_t hal_divmodu32(unsigned int a, unsigned int b);

#endif