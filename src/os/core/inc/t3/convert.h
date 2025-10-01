// https://en.wikipedia.org/wiki/International_System_of_Units

#pragma once

#include "t3/core.h"


#define SPEED_OF_SOUND_M_S 343.0f
#define SPEED_OF_SOUND_CM_S 34300.0f


typedef enum {
    SI_FACTOR_PETA = 15,
    SI_FACTOR_TERA = 12,
    SI_FACTOR_GIGA = 9,
    SI_FACTOR_MEGA = 6,
    SI_FACTOR_KILO = 3,
    SI_FACTOR_HECTO = 2,
    SI_FACTOR_DECA = 1,
    SI_FACTOR_BASE = 0,
    SI_FACTOR_DECI = -1,
    SI_FACTOR_CENTI = -2,
    SI_FACTOR_MILLI = -3,
    SI_FACTOR_MICRO = -6,
    SI_FACTOR_NANO = -9,
    SI_FACTOR_PICO = -12,
    SI_FACTOR_FEMTO = -15,
    SI_FACTOR_ATTO = -18,
    SI_FACTOR_ZEPTO = -21,
    SI_FACTOR_INVALID = -99,
} si_factor_t;


typedef enum {
    // base units
    SI_UNIT_SECOND,
    SI_UNIT_METRE,
    SI_UNIT_GRAM,
    SI_UNIT_AMPERE,
    SI_UNIT_KELVIN,
    SI_UNIT_MOLE,
    SI_UNIT_CANDELA,
    // derived units
    SI_UNIT_RADIAN,
    SI_UNIT_STERADIAN,
    SI_UNIT_HERTZ,
    SI_UNIT_NEWTON,
    SI_UNIT_PASCAL,
    SI_UNIT_JOULE,
    SI_UNIT_WATT,
    SI_UNIT_COULOMB,
    SI_UNIT_VOLT,
    SI_UNIT_FARAD,
    SI_UNIT_OHM,
    SI_UNIT_SIEMENS,
    SI_UNIT_WEBER,
    SI_UNIT_TESLA,
    SI_UNIT_HENRY,
    SI_UNIT_CELSIUS,
    SI_UNIT_LUMEN,
    SI_UNIT_LUX,
    SI_UNIT_BECQUEREL,
    SI_UNIT_GRAY,
    SI_UNIT_KATAL,
    SI_UNIT_INVALID,
} si_unit_t;

typedef struct {
    double value;
    si_unit_t unit;
    si_factor_t factor;
} si_value_t;
#define SI_VALUE(_value, _unit, _factor) ((si_value_t){ .value = _value, .unit = _unit, .factor = _factor })
#define SI_VALUE_INVALID SI_VALUE(0.0, SI_UNIT_INVALID, SI_FACTOR_INVALID)
#define SI_VALUE_IS_VALID(_val) ((_val)->unit != SI_UNIT_INVALID && (_val)->factor != SI_FACTOR_INVALID)

#if OS_CAPS(CORE_NULLABLE)
typedef struct {
    bool has_value;
    si_value_t value;
} nullable_si_value_t;
#define __DEFAULT_VALUE_si_value NULL
#endif

typedef struct {
    float value;
    si_unit_t unit;
    si_factor_t factor;
} si_valuef_t;
#define SI_VALUEF(_value, _unit, _factor) ((si_valuef_t){ .value = _value, .unit = _unit, .factor = _factor })
#define SI_VALUEF_INVALID SI_VALUEF(0.0f, SI_UNIT_INVALID, SI_FACTOR_INVALID)
#define SI_VALUEF_IS_VALID(_val) ((_val)->unit != SI_UNIT_INVALID && (_val)->factor != SI_FACTOR_INVALID)

// TODO: "unit" on si_value_t is a little redundant when used in si_range_t since both 
// min and max must have the same unit. ideally there would be one unit field shared by both,
// but it does make some functions simpler and allows passing min/max directly
// as si_value_t parameters instead of having to create a new si_value_t first.
typedef struct {
    si_value_t min;
    si_value_t max;
} si_range_t;
#define SI_RANGE(_min, _max, _unit, _factor) ((si_range_t){ .min = SI_VALUE(_min, _unit, _factor), .max = SI_VALUE(_max, _unit, _factor) })
#define SI_RANGE_INVALID ((si_range_t){ .min = SI_VALUE_INVALID, .max = SI_VALUE_INVALID })
#define SI_RANGE_IS_VALID(_range) (SI_VALUE_IS_VALID(&(_range)->min) && SI_VALUE_IS_VALID(&(_range)->max) && (_range)->min.unit == (_range)->max.unit)

typedef struct {
    si_valuef_t min;
    si_valuef_t max;
} si_rangef_t;
#define SI_RANGEF(_min, _max, _unit, _factor) ((si_rangef_t){ .min = SI_VALUEF(_min, _unit, _factor), .max = SI_VALUEF(_max, _unit, _factor) })
#define SI_RANGEF_INVALID ((si_rangef_t){ .min = SI_VALUEF_INVALID, .max = SI_VALUEF_INVALID })
#define SI_RANGEF_IS_VALID(_range) (SI_VALUEF_IS_VALID(&(_range)->min) && SI_VALUEF_IS_VALID(&(_range)->max) && (_range)->min.unit == (_range)->max.unit)

typedef struct {
    si_value_t distance;
    si_value_t time;
} si_speed_t;
#define SI_SPEED(_dist_val, _dist_factor, _speed_val, _speed_factor) ((si_speed_t){ .distance = SI_VALUE(_dist_val, SI_UNIT_METRE, _dist_factor), .time = SI_VALUE(_speed_val, SI_UNIT_SECOND, _speed_factor) })


double si_convert(double value, si_factor_t from, si_factor_t to);
float si_convertf(float value, si_factor_t from, si_factor_t to);

si_value_t si_value_convert(si_value_t *from, si_factor_t to);

si_range_t si_range_convert(si_range_t *from, si_factor_t to);

si_speed_t speed_of_sound(si_factor_t dist_factor, si_factor_t time_factor);
si_value_t distance_of_sound(si_value_t *time, si_factor_t dist_factor);