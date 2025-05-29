#pragma once


#include "t3/core.h"
#include "t3/rp2/rp2_config.h"
#include "t3/core/log.h"
#include "t3/hal/sys.h"
#include "pico/stdlib.h"

#if __RP2040__
#include "hardware/regs/m0plus.h"
#elif __RP2350__
#include "hardware/regs/m33.h"
#include "hardware/regs/m33_eppb.h"
#else
#error "unable to determine a valid RP2 chipset"
#endif


// #define PICO_USE_STACK_GUARDS 1


void async_reset();