#pragma once

#include PORT_CONFIG_INCLUDE
#include "config_build.h"

#ifndef CFG_PORT_SLEEP_MS
#define CFG_PORT_SLEEP_MS 0
#endif


/* OS level config values and macros that can be overridden by a port or module */


#ifndef CFG_USR_THREADING_ENABLED
#define CFG_USR_THREADING_ENABLED 0
#endif

#ifndef CFG_USR_ACTORS_ENABLED
#define CFG_USR_ACTORS_ENABLED 1
#endif

#ifndef CFG_SYS_MEM_TOTAL
#define CFG_SYS_MEM_TOTAL 1024 * 256
#endif
#ifndef CFG_SYS_FLASH_TOTAL
#define CFG_SYS_FLASH_TOTAL 1024 * 256
#endif

#ifndef CFG_SYS_UPDATE_INTERVAL_MS
#define CFG_SYS_UPDATE_INTERVAL_MS 10
#endif

#ifndef CFG_SYS_SYSTICK_ENABLED
#define CFG_SYS_SYSTICK_ENABLED 1
#endif

#ifndef CFG_USR_PRINT_FRAME_ALLOCS
#define CFG_USR_PRINT_FRAME_ALLOCS 1
#endif

