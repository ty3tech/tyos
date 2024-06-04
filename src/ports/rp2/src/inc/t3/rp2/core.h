#pragma once

#include "sys.h"
#include "pico.h"
#include "pico/stdlib.h"
#include "t3/core.h"
#include "t3/log.h"


#define PICO_USE_STACK_GUARDS 1


void async_reset();