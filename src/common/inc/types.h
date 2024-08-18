#pragma once

#include <setjmp.h>
#include "ids.h"

// TODO: move more global shared types here



// NULL
#ifndef NULL
#ifdef __cplusplus
#define NULL    0
#else
#define NULL    ((void *)0)
#endif
#endif



// BOOL
#ifndef _STDBOOL_H
#define _STDBOOL_H
#ifndef __cplusplus
#define bool	_Bool
#if defined __STDC_VERSION__ && __STDC_VERSION__ > 201710L
#define true	((_Bool)+1u)
#define false	((_Bool)+0u)
#else
#define true	1
#define false	0
#endif
#else /* __cplusplus */
/* Supporting _Bool in C++ is a GCC extension.  */
#define _Bool	bool
#endif /* __cplusplus */
/* Signal that all the definitions are present.  */
#define __bool_true_false_are_defined	1
#endif	/* stdbool.h */



// TODO: in use by LWIP lib...
// #ifndef i8_t
// typedef signed char i8_t;
// #endif

// #ifndef u8_t
// typedef unsigned char u8_t;
// #endif

// #ifndef i16_t
// typedef signed short i16_t;
// #endif

// #ifndef u16_t
// typedef unsigned short u16_t;
// #endif

// #ifndef i32_t
// typedef signed int i32_t;
// #endif

// #ifndef u32_t
// typedef unsigned int u32_t;
// #endif

// #ifndef i64_t
// typedef signed long long i64_t;
// #endif

// #ifndef u64_t
// typedef unsigned long long u64_t;
// #endif

// #ifndef SIZE_MAX
// #define SIZE_MAX ((len_t)-1)
// #endif

// #ifndef f32_t
// typedef float f32_t;
// #endif

// #ifndef f64_t
// typedef double f64_t;
// #endif


typedef void *ptr_t;
typedef void **ptr_list_t;
typedef jmp_buf jmp_t;
typedef int(*ex_handler_t)(jmp_t jmp);

// ******** PRIMITIVES ********
typedef unsigned long llen_t;
typedef unsigned int len_t;
typedef unsigned short mlen_t;
typedef unsigned char slen_t;
typedef unsigned char byte_t;
typedef void* impl_t;
typedef unsigned char inst_num_t;
typedef unsigned int claims_mask_t;
typedef unsigned char priority_t;

// time
typedef double time_base_t;
typedef unsigned long ticks_t;
typedef unsigned int frame_t;


typedef unsigned char flags8_t;
typedef unsigned short flags16_t;
typedef unsigned int flags32_t;
typedef unsigned long flags64_t;


#define PRIORITY_MAX MAX_TYPE_VALUE(priority_t)
#define PRIORITY_MIN 0

#define INST_NUM_INVALID (MAX_TYPE_VALUE(inst_num_t) - 1)
#define INST_NUM_MAX (INST_NUM_INVALID - 1)

// ******** ENUMS ********
typedef enum {
    // failure codes
    CODE_ERROR = -1,
    CODE_NULL_REF = -2,
    CODE_INVALID_TYPE = -3,
    CODE_INVALID_SIZE = -4,
    CODE_INVALID_STATE = -5,
    CODE_INVALID_ACTION = -6,
    CODE_INVALID_PARAM = -7, // TODO: rename to CODE_INVALID_ARG?
    CODE_INVALID_DATA = -8,
    CODE_INVALID_DATATYPE = -9,
    CODE_INVALID_ID = -10,
    CODE_INVALID_OPTION = -11,
    CODE_INVALID_ARGS = -12,
    CODE_TIMEOUT = -20,
    CODE_OVERFLOW = -21,
    CODE_LOCKED = -22,
    CODE_REQUIRED = -23,
    CODE_ALLOC_FAIL = -30,
    CODE_FREE_FAIL = -31,
    CODE_CLAIM_FAIL,
    CODE_ALREADY_CLAIMED,
    CODE_PARSE_FAIL,
    CODE_INIT_FAIL,
    CODE_RESOURCE_UNAVAILABLE,
    CODE_INVALID_SELECTION,
    CODE_KEY_NOT_FOUND,
    CODE_KEY_EXISTS,
    CODE_UNIMPLEMENTED,
    CODE_UNSUPPORTED,
    CODE_TIMING_ERROR,
    CODE_VALIDATION_FAILURE,
    CODE_PORT_ERROR,
    // GUI errors
    CODE_OUT_OF_BOUNDS,
    // success codes
    CODE_SUCCESS = 0,
    // non-failure codes
    CODE_UNHANDLED,
    CODE_HANDLED,
    CODE_NO_DATA,
    CODE_INSUFFICIENT_DATA,
    CODE_INSUFFICIENT_SPACE,
    CODE_TRUNCATED,
} code_t;



//======== STRINGS ========//
// TODO: these types all assume we won't be using wide chars or unicode
// or text blobs larger than 256 bytes. they are for storing and 
// transmitting short strings, not for large text data.
#define TEXT_LEN 256

typedef unsigned char str_len_t;
typedef char text_t[TEXT_LEN];

typedef struct {
    const char *text;
    // union {
        str_len_t len;
        bool null_term; // only needs one or the other ??
    // };
    bool was_allocated;
} str_t;

// TODO: change all refs to STR_EMPTY
#define EMPTY_STR (str_t){0} 
#define STR_EMPTY (str_t){0}



// ******** STRUCTS ********
typedef struct {
    void *(*alloc)(len_t size);
    void *(*alloc0)(len_t size);
    void (*free)(void *ptr);
    void *(*realloc)(void *ptr, len_t size);
    void *(*realloc0)(void *ptr, len_t size);
    void *(*calloc)(len_t count, len_t size);
    void *(*copy)(void *dest, const void *src, len_t len);
    char *(*strdup)(const char *str);
} allocator_t;

typedef struct {
    byte_t *buf;
    len_t size;
    bool allocd;
} bytes_t;

typedef struct __bytes_queue {
    bytes_t *data;
    struct __bytes_queue *next;
} bytes_queue_t;

typedef struct {
    claims_mask_t mask;
    // TODO: void *claimants;
    inst_num_t min_allowed;
    inst_num_t max_allowed;
} hw_claim_t;


struct __board;

struct __hashtable;

typedef int(*equality_comparer_t)(void *a, void *b);

