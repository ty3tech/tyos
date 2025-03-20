#pragma once

#include "t3/rp2/core.h"
#include "t3/sys/proc.h"

#if OS_CAPS(SYS_PROC)

#include "pico/multicore.h"


void rp2_async_proc_reset();

#endif
