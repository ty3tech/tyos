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

double si_convert(double value, si_factor_t from, si_factor_t to) {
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

float si_convertf(float value, si_factor_t from, si_factor_t to) {
    float mult =  __si_factor_diff_multiplierf(from, to);
    return value * mult;
}

si_value_t si_value_convert(si_value_t *from, si_factor_t to) {
    if (from == NULL || SI_VALUE_IS_VALID(from) || to == SI_FACTOR_INVALID) {
        // TODO: should we log an error here? there are times where it might be useful
        // when you're not expecting an invalid value, but it also makes it easy to
        // simply run a value through convert without checking first if it doesn't
        // matter to the caller if the value is invalid.
        // error(CODE_INVALID_ARGS, "si_value_convert: invalid args");
        return SI_VALUE_INVALID;
    }

    if (from->factor == to) return *from;

    si_value_t result = {0};
    result.value = si_convert(from->value, from->factor, to);
    result.unit = from->unit;
    result.factor = to;
    return result;
}

si_range_t si_range_convert(si_range_t *from, si_factor_t to) {
    if (!SI_RANGE_IS_VALID(from) || to == SI_FACTOR_INVALID) {
        // error(CODE_INVALID_ARGS, "si_range_convert: invalid args");
        return SI_RANGE_INVALID;
    }

    if (from->min.factor == to && from->max.factor == to) return *from;

    si_range_t result = {0};
    result.min = si_value_convert(&from->min, to);
    result.max = si_value_convert(&from->max, to);
    return result;
}

si_speed_t speed_of_sound(si_factor_t dist_factor, si_factor_t time_factor) {
    si_speed_t result = {0};

    if (dist_factor != SI_FACTOR_BASE) {
        result.distance = SI_VALUE(si_convertf(SPEED_OF_SOUND_M_S, SI_FACTOR_BASE, dist_factor), SI_UNIT_METRE, dist_factor);
    } else {
        result.distance = SI_VALUE(SPEED_OF_SOUND_M_S, SI_UNIT_METRE, SI_FACTOR_BASE);
    }

    if (time_factor != SI_FACTOR_BASE) {
        result.time = SI_VALUE(si_convertf(1.0f, SI_FACTOR_BASE, time_factor), SI_UNIT_SECOND, time_factor);
    } else {
        result.time = SI_VALUE(1.0f, SI_UNIT_SECOND, SI_FACTOR_BASE);
    }

    return result;
}

si_value_t distance_of_sound(si_value_t *time, si_factor_t dist_factor) {
    si_value_t result = {0};

    double sec = si_convert(time->value, time->factor, SI_FACTOR_BASE);
    double dist_m = SPEED_OF_SOUND_M_S * sec;

    result.value = si_convert(dist_m, SI_FACTOR_BASE, dist_factor);
    result.unit = SI_UNIT_METRE;
    result.factor = dist_factor;
    return result;
}