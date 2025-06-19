#pragma once

#include "t3/hal/core.h"




typedef struct {
    int32_t quotient;
    float remainder;
} divmodf_result_t;

typedef struct {
    uint32_t quotient;
    uint32_t remainder;
} divmodu32_result_t;

typedef struct {
    uint64_t quotient;
    uint64_t remainder;
} divmodu64_result_t;

#if HAL_CAPS(DIVIDER)
uint32_t hal_div_u32u32(uint32_t a, uint32_t b);

extern divmodf_result_t hal_divmodf(float a, float b);
extern divmodu32_result_t hal_divmodu32(uint32_t a, uint32_t b);
#endif

#if HAL_CAPS(DIVIDER64)
uint64_t hal_div_u64u64(uint64_t a, uint64_t b);
extern divmodu64_result_t hal_divmodu64(uint64_t a, uint64_t b);
#endif