#pragma once

#include "t3/core.h"
#include "t3/io/pins.h"
#include "t3/rp2/core.h"
#include "t3/hal/pwm.h"


#if OS_CAPS(IO_PWM_OUT)

#include "hardware/pwm.h"


#define PWM_MAX_TOP 65534
#define PWM_AB_CHANNELS_PER_SLICE 2
#define PWM_SLICE_COUNT NUM_PWM_SLICES

#endif