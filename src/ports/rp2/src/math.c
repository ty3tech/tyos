#include "t3/rp2/core.h"
#include "t3/hal/math.h"
#include "pico/float.h"

divmodf_result_t hal_divmodf(float a, float b) {
    divmodf_result_t result;
    result.remainder = remquof(a, b, &result.quotient);
    return result;
}

