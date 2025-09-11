// https://en.wikipedia.org/wiki/International_System_of_Units

#pragma once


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
} si_factor_t;


typedef enum {
    SI_UNIT_SECOND,
    SI_UNIT_METRE,
    SI_UNIT_GRAM,
    SI_UNIT_VOLT,
    SI_UNIT_AMPERE,
    SI_UNIT_WATT,
    SI_UNIT_OHM,
    SI_UNIT_FARAD,
    SI_UNIT_HENRY,
    SI_UNIT_KELVIN,
    SI_UNIT_MOLE,
    SI_UNIT_CANDELA,
    SI_UNIT_RADIAN,
} si_unit_t;

typedef struct {
    double value;
    si_unit_t unit;
    si_factor_t factor;
} si_value_t;
#define SI_VALUE(_value, _unit, _factor) ((si_value_t){ .value = _value, .unit = _unit, .factor = _factor })

typedef struct {
    float value;
    si_unit_t unit;
    si_factor_t factor;
} si_valuef_t;
#define SI_VALUEF(_value, _unit, _factor) ((si_valuef_t){ .value = _value, .unit = _unit, .factor = _factor })

typedef struct {
    si_value_t distance;
    si_value_t time;
} si_speed_t;
#define SI_SPEED(_dist_val, _dist_factor, _speed_val, _speed_factor) ((si_speed_t){ .distance = SI_VALUE(_dist_val, SI_UNIT_METRE, _dist_factor), .time = SI_VALUE(_speed_val, SI_UNIT_SECOND, _speed_factor) })


double convert_si(double value, si_factor_t from, si_factor_t to);
float convertf_si(float value, si_factor_t from, si_factor_t to);

si_value_t si_value_convert(si_value_t *from, si_factor_t to);

si_speed_t speed_of_sound(si_factor_t dist_factor, si_factor_t time_factor);
si_value_t distance_of_sound(si_value_t *time, si_factor_t dist_factor);