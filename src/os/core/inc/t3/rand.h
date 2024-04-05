#ifdef T3_MOD_CORE_RAND

#pragma once

#include "t3/core.h"


#ifdef HAL_CAPS_RAND

float randf();
uint32_t rand32();
uint64_t rand64();
int32_t rand_int(int32_t min_inc, uint32_t max_inc);
uint8_t rand_byte(uint8_t min_inc, uint8_t max_inc);
int32_t rand_range(int32_t min_inc, uint32_t max_exc);
bool rand_chance(float chance);
uint8_t rand_flag(uint8_t min, uint8_t max);

#endif

#endif