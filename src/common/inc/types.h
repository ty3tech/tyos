#pragma once


#include "t3_config.h"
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


#define MAX_BIT_VALUE(_int_size_bits) ((1 << _int_size_bits) - 1)
#define MAX_INT_VALUE(_int_size_bytes) MAX_BIT_VALUE(_int_size_bytes * BITS_PER_BYTE)
#define MAX_TYPE_VALUE(_type) MAX_INT_VALUE(sizeof(_type))


typedef enum {
    DATATYPE_NULL,

    DATATYPE_BOOL,
    DATATYPE_TRUE,
    DATATYPE_FALSE,

    DATATYPE_INTEGER,
    DATATYPE_UINT,
    DATATYPE_INT,
    DATATYPE_UINT8,
    DATATYPE_BYTE = DATATYPE_UINT8,
    DATATYPE_INT8,
    DATATYPE_CHAR = DATATYPE_INT8,
    DATATYPE_UINT16,
    DATATYPE_INT16,
    DATATYPE_UINT32,
    DATATYPE_INT32,
    DATATYPE_UINT64,
    DATATYPE_INT64,
    DATATYPE_ENUM,

    DATATYPE_DECIMAL,
    DATATYPE_FLOAT32, // single?
    DATATYPE_FLOAT64, // double?
    DATATYPE_CURRENCY,
    
    DATATYPE_TIME,
    DATATYPE_TICKS,
    DATATYPE_TIME_PREC,
// #if CAPS(CORE, TIME)
    DATATYPE_DATETIME,
    DATATYPE_DATE,
    DATATYPE_TIMESPAN,
// #endif

    DATATYPE_STRING,
    DATATYPE_SINGLE_STR,
    DATATYPE_DOUBLE_STR,
    DATATYPE_CURRENCY_STR,

    DATATYPE_PTR,
    DATATYPE_OBJECT,
    DATATYPE_BUF,
    DATATYPE_BYTES,
    DATATYPE_BLOB,

    DATATYPE_CONTAINER,
    DATATYPE_ARRAY,
    DATATYPE_HASHTABLE,
    DATATYPE_LINKLIST,
    DATATYPE_ARRAYLIST,
    DATATYPE_POOL,

    DATATYPE_SPECIAL = 99,
    // special datatypes where the value is meaningful
    // DATATYPE_LEN* are used to specify the length of the following data list/blob/etc.
    // the size can be calculated by subtracting DATATYPE_LEN (i.e. DATATYPE_LEN8(108) - DATATYPE_LEN(100) = 8bits)
    DATATYPE_LEN = 100,
    DATATYPE_LEN8 = 108,
    DATATYPE_LEN16 = 116,
    DATATYPE_LEN32 = 132,
    DATATYPE_LEN64 = 164,

    // datatype aliases need to come last because they reset the enum auto-increment
    DATATYPE_UNKNOWN,
} datatype_t;

typedef struct {
    datatype_t datatype;
    void *a;
    void *b;
} datatype_comparison_t;


#define INT16_FMT CFG_PORT_INT16_FORMAT
#define UINT16_FMT CFG_PORT_UINT16_FORMAT
#define INT32_FMT CFG_PORT_INT32_FORMAT
#define UINT32_FMT CFG_PORT_UINT32_FORMAT
#define INT64_FMT CFG_PORT_INT64_FORMAT
#define UINT64_FMT CFG_PORT_UINT64_FORMAT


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

// index_t represents a 0-based index into a collection or array. any negative value is considered an error code.
typedef long index_t;
// vlen_t represents a 0-based length or size of a collection or array. any negative value is considered an error code.
typedef long vlen_t;
typedef unsigned long llen_t;
typedef unsigned int len_t;
typedef unsigned short mlen_t;
typedef unsigned char slen_t;

#define INDEX_INVALID -1
#define INDEX_NOT_FOUND -2

typedef unsigned char byte_t;
typedef void* impl_t;
typedef unsigned char inst_num_t;
typedef unsigned char priority_t;

typedef char char_t;



// time
// TODO: should these live within core/time.h?
typedef double time_base_t;
typedef CFG_PORT_TICKS_TYPE ticks_t;
typedef uint64_t frame_t;

#define TICKS_MAX ((ticks_t)MAX_TYPE_VALUE(CFG_PORT_TICKS_TYPE))


typedef unsigned char flags8_t;
typedef unsigned short flags16_t;
typedef unsigned int flags32_t;
typedef unsigned long flags64_t;

typedef unsigned short str_dbl_t;


#define PRIORITY_MAX MAX_TYPE_VALUE(priority_t)
#define PRIORITY_MIN 0

#define INST_NUM_INVALID (MAX_TYPE_VALUE(inst_num_t) - 1)
#define INST_NUM_MAX (INST_NUM_INVALID - 1)

// ******** ENUMS ********
typedef enum {
    // failure codes
    __CODE_ERROR_END =  -100,
    CODE_PANIC,
    CODE_NULL_REF,
    CODE_NOT_FOUND,
    CODE_INVALID_TYPE,
    CODE_INVALID_SIZE,
    CODE_INVALID_STATE,
    CODE_INVALID_OPERATION,
    CODE_INVALID_ACTION, // TODO: remove one of INVALID_OPERATION or INVALID_ACTION?
    CODE_INVALID_PARAM, // TODO: rename to CODE_INVALID_ARG?
    CODE_INVALID_DATA,
    CODE_INVALID_DATATYPE,
    CODE_INVALID_ID,
    CODE_INVALID_OPTION,
    CODE_INVALID_ARGS,
    CODE_COLLECTION_EMPTY,
    CODE_TIMEOUT,
    CODE_IO_ERROR,
    CODE_OVERFLOW,
    CODE_LOCKED,
    CODE_REQUIRED,
    CODE_ALLOC_FAIL,
    CODE_FREE_FAIL,
    CODE_OPERATION_FAIL,
    CODE_CLAIM_FAIL,
    CODE_RELEASE_FAIL,
    CODE_ALREADY_CLAIMED,
    CODE_ALREADY_INITIALIZED,
    CODE_DUPLICATE,
    CODE_PARSE_FAIL,
    CODE_INIT_FAIL,
    CODE_IRQ_ERROR,
    CODE_RESOURCE_UNAVAILABLE,
    CODE_OUT_OF_MEMORY,
    CODE_RESERVED,
    CODE_INDEX_OUT_OF_RANGE,
    CODE_INVALID_SELECTION,
    CODE_KEY_NOT_FOUND,
    CODE_KEY_EXISTS,
    CODE_UNIMPLEMENTED,
    CODE_UNSUPPORTED,
    CODE_TIMING_ERROR,
    CODE_VALIDATION_FAILURE,
    CODE_PORT_ERROR,
    CODE_HAL_CAPS_UNSUPPORTED,
    CODE_OS_CAPS_UNSUPPORTED,
    CODE_ACCESS_DENIED,
    CODE_STREAM_NOT_SEEKABLE,
    CODE_STREAM_NOT_WRITABLE,
    CODE_STREAM_NOT_READABLE,
    // network errors
    CODE_NETWORK_ERROR,
    CODE_HTTP_ERROR,
    // GUI errors
    CODE_OUT_OF_BOUNDS,
    CODE_READ_ONLY,
    CODE_WRITE_ONLY,
    CODE_TEST_FAIL,
    CODE_STACK_OVERFLOW,
    CODE_FORMAT_ERROR,
    CODE_TEST_ERROR,
    CODE_DISPOSED,
    CODE_ERROR = -1,

    // success codes
    CODE_SUCCESS = 0,
    // non-failure codes
    CODE_PARTIAL_SUCCESS,
    CODE_UNHANDLED,
    CODE_HANDLED,
    CODE_NO_DATA,
    CODE_NO_CHANGE,
    CODE_INSUFFICIENT_DATA,
    CODE_INSUFFICIENT_SPACE,
    CODE_TRUNCATED,
    CODE_WRAPPED,
    CODE_IN_PROGRESS,
    CODE_ALLOCATED,
} code_t;

// TODO: print_code function, maybe generated code strings for each code_t value only used in debug

// TODO: should SUCCESS be result >= CODE_SUCCESS? or we just consider that !FAILURE?
#define SUCCESS (result == CODE_SUCCESS)
#define FAILURE (result < CODE_SUCCESS)
#define RETURN_ON_FAILURE if (result < CODE_SUCCESS) return result
#define MSG_ON_FAILURE(msg, ...) if (FAILURE) return error(result, msg, __VA_ARGS__)

typedef enum {
    BIT_ORDER_LSB = 0,
    BIT_ORDER_MSB = 1,
} bit_order_t;

typedef enum {
    BYTE_ORDER_LSB = 0,
    BYTE_ORDER_MSB = 1,
} byte_order_t;

#define BITS_PER_BYTE 8


//======== STRINGS ========//
// TODO: these types all assume we won't be using wide chars or unicode
// or text blobs larger than 256 bytes. they are for storing and 
// transmitting short strings, not for large text data.
#define TEXT_LEN 255

typedef unsigned char str_len_t;
typedef char text_t[TEXT_LEN];

typedef struct {
    char *text;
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







#define IDGEN_INIT { \
    .__next_id = 1 \
}

#define IDGEN_CREATE(_name) \
static idgen_t __##_name##_ids = IDGEN_INIT

#define IDGEN_NEXT(_name) idgen_next(&__##_name##_ids)

typedef struct {
    id32_t __next_id;
} idgen_t;


struct __board;

struct __hashtable;

typedef int(*equality_comparer_t)(void *a, void *b);

