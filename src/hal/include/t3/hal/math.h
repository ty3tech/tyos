#pragma once


#include "t3/core.h"


typedef struct {
    int quotient;
    float remainder;
} divmodf_result_t;

typedef struct {
    uint32_t quotient;
    uint32_t remainder;
} divmodu32_result_t;

// uint32_t hal_div_u32u32(uint32_t a, uint32_t b);

extern divmodf_result_t hal_divmodf(float a, float b);
extern divmodu32_result_t hal_divmodu32(float a, float b);
