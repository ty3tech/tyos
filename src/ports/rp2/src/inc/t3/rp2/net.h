#pragma once


#include "t3/rp2/core.h"
#include "t3/hal/net.h"
#include "lwipopts.h"

#define IP_ADDR_T 1

code_t rp2_net_init();
code_t rp2_net_deinit();
