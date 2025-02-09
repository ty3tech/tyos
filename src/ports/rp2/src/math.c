#include "t3/rp2/core.h"
#include "t3/hal/math.h"
#include "pico/float.h"
#include "hardware/divider.h"



#if HAL_CAPS(DIVIDER)

uint32_t hal_div_u32u32(uint32_t a, uint32_t b) {
    return div_u32u32(a, b);
}

divmodf_result_t hal_divmodf(float a, float b) {
    divmodf_result_t result;
    result.remainder = remquof(a, b, &result.quotient);
    return result;
}

extern divmodf_result_t hal_divmodf(float a, float b);

extern divmodu32_result_t hal_divmodu32(unsigned int a, unsigned int b) {
    divmod_result_t result = hw_divider_divmod_u32(a, b);
    return (divmodu32_result_t) {
        .quotient = result & 0xFFFFFFFF,
        .remainder = result >> 32
    };
}

#endif