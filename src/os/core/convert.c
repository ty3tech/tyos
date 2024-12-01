#include "t3/convert.h"
#include "t3/math.h"
#include <math.h>


// static double __si_factor_from_multiplier(si_factor_t factor) {
//     if (factor > 0) {
//         return pow(1.0 / 10.0, -factor);
//     } else if (factor < 0) {
//         return pow(10.0, factor);
//     } else {
//         return 1.0;
//     }
// }

// static double __si_factor_to_multiplier(si_factor_t factor) {
//     if (factor > 0) {
//         return pow(10.0, factor);
//     } else if (factor < 0) {
//         return pow(1.0 / 10.0, -factor);
//     } else {
//         return 1.0;
//     }
// }

static double __si_factor_diff_multiplier(si_factor_t from, si_factor_t to) {
    return pow(10.0, to - from);
}

double convert_si(double value, si_factor_t from, si_factor_t to) {
    if (from == to) return value;

    return value * __si_factor_diff_multiplier(from, to);
}


static double __si_factor_diff_multiplierf(si_factor_t from, si_factor_t to) {
    int diff = to - from;
    if (diff > 0) {
        return powf(1.0 / 10.0, diff);
    } else if (diff < 0) {
        return powf(10.0, diff);
    } else {
        return 1.0;
    }
}

float convertf_si(float value, si_factor_t from, si_factor_t to) {
    float mult =  __si_factor_diff_multiplierf(from, to);
    return value * mult;
}

