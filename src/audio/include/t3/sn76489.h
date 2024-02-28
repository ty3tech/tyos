#pragma once

#include <stdlib.h>
#include "pico/stdlib.h"
#include "t3/core.h"

#define CLK_SPEED SYS_CLK_MHZ / 80

#define NUM_CHANNELS 4
#define MAX_ATTEN 0b1110
#define ATTEN_MUTE 0b1111

typedef struct {
    uint clock;
    uint ce;
    uint we;
    uint rdy;

} sn76589_t;