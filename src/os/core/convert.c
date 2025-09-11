#include "t3/convert.h"
#include "t3/math.h"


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

    double mult = __si_factor_diff_multiplier(from, to);
    return value / mult;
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



si_value_t si_value_convert(si_value_t *from, si_factor_t to) {
    if (from->factor == to) return *from;

    si_value_t result = {0};
    result.value = convert_si(from->value, from->factor, to);
    result.unit = from->unit;
    result.factor = to;
    return result;
}


si_speed_t speed_of_sound(si_factor_t dist_factor, si_factor_t time_factor) {
    si_speed_t result = {0};

    if (dist_factor != SI_FACTOR_BASE) {
        result.distance = SI_VALUE(convertf_si(SPEED_OF_SOUND_M_S, SI_FACTOR_BASE, dist_factor), SI_UNIT_METRE, dist_factor);
    } else {
        result.distance = SI_VALUE(SPEED_OF_SOUND_M_S, SI_UNIT_METRE, SI_FACTOR_BASE);
    }

    if (time_factor != SI_FACTOR_BASE) {
        result.time = SI_VALUE(convertf_si(1.0f, SI_FACTOR_BASE, time_factor), SI_UNIT_SECOND, time_factor);
    } else {
        result.time = SI_VALUE(1.0f, SI_UNIT_SECOND, SI_FACTOR_BASE);
    }

    return result;
}

si_value_t distance_of_sound(si_value_t *time, si_factor_t dist_factor) {
    si_value_t result = {0};

    double sec = convert_si(time->value, time->factor, SI_FACTOR_BASE);
    double dist_m = SPEED_OF_SOUND_M_S * sec;

    result.value = convert_si(dist_m, SI_FACTOR_BASE, dist_factor);
    result.unit = SI_UNIT_METRE;
    result.factor = dist_factor;
    return result;
}