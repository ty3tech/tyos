#pragma once

#include "t3/hal/core.h"

#ifdef HAL_CAPS_RAND

extern uint64_t hal_rand64();
extern uint32_t hal_rand32();

#endif