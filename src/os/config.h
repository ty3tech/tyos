#pragma once

#include PORT_CONFIG_INCLUDE


/* OS level config values and macros that can be overridden by a port or module */


#ifndef CFG_THREADING_ENABLED
#define CFG_THREADING_ENABLED 0
#endif

#ifndef CFG_ACTORS_ENABLED
#define CFG_ACTORS_ENABLED 1
#endif

