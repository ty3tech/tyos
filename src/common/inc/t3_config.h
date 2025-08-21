#pragma once



#define BYTE_SIZE_STEP 1024

#define KB_SIZE BYTE_SIZE_STEP
#define MB_SIZE (KB * BYTE_SIZE_STEP)
#define GB_SIZE (MB * BYTE_SIZE_STEP)

#define MB(x) (x * MB_SIZE)
#define KB(x) (x * KB_SIZE)
#define GB(x) (x * GB_SIZE)


// TODO: multi-module config support
// TODO: just generate this file?
#include "t3_config_generated.h"


// ensure that the main DEBUG macro is defined if the confic is set
#if CFG_USR_DEBUG
#ifdef DEBUG
#undef DEBUG
#endif
#define DEBUG CFG_USR_DEBUG
#ifdef RELEASE
#undef RELEASE
#endif
#elif !defined(RELEASE)
#define RELEASE 1
#ifdef DEBUG
#undef DEBUG
#endif
#endif


/*
// #define DEFINED(_macro) \
//     (__builtin_strcmp(""#_macro, STRINGIFY(_macro)))


// #define DEFINED(MACRO)    ({ \
//     _Static_assert(__builtin_constant_p(_builtin_strcmp("" #MACRO, STRINGIFY(MACRO))) == 1, "Not compile-time!"); \
//     strcmp("" #MACRO, STRINGIFY(MACRO)); \
//     })

// #define STRINGIFY(x) #x

// #define IS_DEFINED(MACRO) \
// (sizeof(STRINGIFY(MACRO)) != sizeof(#MACRO))

// #define IS_MACRO(x) (STRINGIFY (x) != #x)


// #define SYS_CFG(_name) CFG_SYS_##_name
// #define PORT_CFG(_name) CFG_PORT_##_name
// #define USR_CFG(_name) CFG_USR_##_name
// #define MOD_CFG(_name) CFG_MOD_##_name

// #define CFG(_name) (MOD_CFG(_name) || USR_CFG(_name) || PORT_CFG(_name) || SYS_CFG(_name))



// #define CFG(_name, _default) \
// ((IS_MACRO(CFG_USR_##_name) ? USR_CFG(_name)) : (\
// (IS_MACRO(CFG_MOD_##_name) ? MOD_CFG(_name)) : (\
// (IS_MACRO(CFG_PORT_##_name) ? CFG_PORT(_name)) : (\
// (IS_MACRO(CFG_SYS_##_name) ? CFG_SYS(_name)) : _default))))

*/


// TODO: don't really need these configs, base/default config should come from config_build...

// #ifndef CFG_PORT_IMPL_SLEEP_MS
// #define CFG_PORT_IMPL_SLEEP_MS 0
// #endif


/* OS level config values and macros that can be overridden by a port or module */


// #ifndef CFG_USR_THREADING_ENABLED
// #define CFG_USR_THREADING_ENABLED 0
// #endif

// #ifndef CFG_USR_ACTORS_ENABLED
// #define CFG_USR_ACTORS_ENABLED 1
// #endif

// #ifndef CFG_SYS_MEM_TOTAL
// #define CFG_SYS_MEM_TOTAL (1024 * 256)
// #endif
// #ifndef CFG_SYS_FLASH_TOTAL
// #define CFG_SYS_FLASH_TOTAL (1024 * 256)
// #endif

// #ifndef CFG_SYS_UPDATE_INTERVAL_MS
// #define CFG_SYS_UPDATE_INTERVAL_MS 10
// #endif

// #ifndef CFG_SYS_SYSTICK_ENABLED
// #define CFG_SYS_SYSTICK_ENABLED 1
// #endif

// #ifndef CFG_USR_PRINT_FRAME_ALLOCS
// #define CFG_USR_PRINT_FRAME_ALLOCS 1
// #endif

