// https://en.wikipedia.org/wiki/International_System_of_Units

#pragma once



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


double convert_si(double value, si_factor_t from, si_factor_t to);
float convertf_si(float value, si_factor_t from, si_factor_t to);