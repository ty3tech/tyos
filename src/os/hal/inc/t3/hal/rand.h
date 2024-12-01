#pragma once

#include "t3/hal/core.h"

#if HAL_CAPS(RAND)

extern uint32_t hal_rand32();
extern uint64_t hal_rand64();
extern code_t hal_rand_bytes(void *buf, len_t size);

#endif