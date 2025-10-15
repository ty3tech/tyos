#pragma once

#include "t3_config_generated.h"

// ensure that the main DEBUG macro is defined if the config is set
#if CFG_SYS_DEBUG
#ifdef DEBUG
#undef DEBUG
#endif
#define DEBUG CFG_SYS_DEBUG
#ifdef RELEASE
#undef RELEASE
#endif
#elif !defined(RELEASE)
#define RELEASE 1
#ifdef DEBUG
#undef DEBUG
#endif
#endif
