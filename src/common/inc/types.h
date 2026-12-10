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


#define MAX_BIT_VALUE(_int_size_bits) (_int_size_bits == 64 ? 0xffffffffffffffff : (1 << _int_size_bits) - 1)
#define MAX_INT_VALUE(_int_size_bytes) MAX_BIT_VALUE((_int_size_bytes * BITS_PER_BYTE))
#define MAX_TYPE_VALUE(_type) MAX_INT_VALUE(sizeof(_type))


typedef enum {
    DATATYPE_NULL,

    DATATYPE_BOOL,
    DATATYPE_OPT,
    DATATYPE_TRUE,
    DATATYPE_FALSE,

    DATATYPE_INTEGER, // TODO: are these ambiguous types helpful? i.e. DATATYPE_INTEGER, DATATYPE_INT, DATATYPE_UINT, etc.
    DATATYPE_ENUM,
    DATATYPE_UINT,
    DATATYPE_UINT8,
    DATATYPE_BYTE = DATATYPE_UINT8,
    DATATYPE_UINT16,
    DATATYPE_UINT32,
    DATATYPE_UINT64,
    DATATYPE_INT,
    DATATYPE_INT8,
    DATATYPE_CHAR = DATATYPE_INT8,
    DATATYPE_INT16,
    DATATYPE_INT32,
    DATATYPE_INT64,

    DATATYPE_DECIMAL,
    DATATYPE_FLOAT32, // single?
    DATATYPE_FLOAT64, // double?
    DATATYPE_CURRENCY,

    DATATYPE_TUPLE,
    DATATYPE_VECTOR2,
    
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
    DATATYPE_FUNC,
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

typedef int (*datatype_compare_t)(datatype_comparison_t *comparison);


#define INT16_FMT CFG_CORE_INT16_FORMAT
#define UINT16_FMT CFG_CORE_UINT16_FORMAT
#define INT32_FMT CFG_CORE_INT32_FORMAT
#define UINT32_FMT CFG_CORE_UINT32_FORMAT
#define INT64_FMT CFG_CORE_INT64_FORMAT
#define UINT64_FMT CFG_CORE_UINT64_FORMAT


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


extern const va_list valist_empty;

/* the ESP32 implementation of va_list includes some hidden fields we can use to determine of a va_list is empty 
    need to find the equivalent for other platforms */
#ifdef __ESP32__
#define VALIST_IS_EMPTY(_valist) (_valist.__va_ndx == 0 && _valist.__va_stk == NULL && _valist.__va_reg == NULL)
#endif
#ifdef __RP2__
/* TODO: find a solution to this that works cross-platform 
    one idea is to wrap the va calls in a custom struct that can determine 
    it's own empty state, kind of described in this article:
    https://stackoverflow.com/questions/11695237/creating-va-list-dynamically-in-gcc-can-it-be-done */
#define VALIST_IS_EMPTY(_valist) (_valist.__ap == NULL)
// #define VALIST_IS_EMPTY(_valist) (false)
#endif


typedef void *ptr_t;
typedef void **ptr_list_t;
typedef jmp_buf jmp_t;
typedef int(*ex_handler_t)(jmp_t jmp);

// ******** PRIMITIVES ********

// index_t represents a 0-based index into a collection or array. any negative value is considered an error code.
typedef int64_t index_t;
typedef int32_t mindex_t;
typedef int16_t sindex_t;

typedef int64_t offset_t;
typedef int32_t moffset_t;
typedef int16_t soffset_t;
// vlen_t generally represents a number that should be non-negative, and the negative values are reserved for error codes
// or communicating results or conditions back to the caller that are not strictly a length.
// for example, when writing to an array stream and returning a vlen_t, positive number would be 'written_count', negative would be an error code
// or a 0-based length or size of a collection or array. any negative value is considered an error code.
typedef int64_t vlen_t;
typedef int32_t mvlen_t;
typedef int16_t svlen_t;
typedef uint64_t llen_t;
typedef uint32_t len_t;
typedef uint16_t mlen_t;
typedef uint8_t slen_t;

typedef int64_t comparison_t;
typedef int32_t mcomparison_t;
typedef int16_t scomparison_t;

#define INDEX_VALID 0
#define INDEX_INVALID -1
#define INDEX_NOT_FOUND -2

#define COMPARISON_EQUAL 0
#define COMPARISON_INVALID ((comparison_t)INT64_MIN)
#define MCOMPARISON_INVALID ((mcomparison_t)INT32_MIN)
#define SCOMPARISON_INVALID ((scomparison_t)INT16_MIN)

typedef unsigned char byte_t;
typedef void* impl_t;

typedef unsigned char inst_num_t;
#define INST_NUM_INVALID (MAX_TYPE_VALUE(inst_num_t) - 1)
#define INST_NUM_MAX (INST_NUM_INVALID - 1)

typedef unsigned char priority_t;
#define PRIORITY_MIN MAX_TYPE_VALUE(priority_t)
#define PRIORITY_MAX 0
#define PRIORITY_DEFAULT (PRIORITY_MIN / 2)
#define GET_PRIORITY(_a, _b) (_a < _b ? -1 : (_a > _b ? 1 : 0))
#define SET_PRIORITY(_base, _offset) (clampu32(_base - _offset, PRIORITY_MAX, PRIORITY_MIN))

typedef struct {
    priority_t priority;
} prioritizable_i;

extern int prioritizable_compare(datatype_comparison_t *comparison);

typedef char char_t;

typedef uint32_t version_num_t;
typedef struct {
    uint8_t major;
    uint8_t minor;
    uint8_t patch;
    uint8_t build;
} version_t;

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






// The result codes: what a code_t can be.
//
// They are kept in two lists and not written straight into the enum, so that the enum
// and the names that code_to_string prints (src/os/core/core.c) are made from the same
// lines and can't get out of step. This is the "X-macro" pattern: a list is a macro
// that calls X once per entry, and whoever uses the list says what X does.
//
// To add a code, add an X(...) line to the right list. Nothing else needs changing.
//  - comments inside the lists have to be /* */ : a // comment would swallow the line
//    continuation.
//  - the values are positions in the list, so a new code in the middle renumbers the
//    ones after it. that is fine inside one build. don't store the numbers anywhere
//    that outlives a build.

// failure codes: negative, counted up from __CODE_ERROR_END. CODE_ERROR is -1.
#define CODE_FAILURE_LIST(X) \
    X(CODE_PANIC)                                                                          \
    X(CODE_NULL_REF)                                                                       \
    X(CODE_NOT_FOUND)                                                                      \
    X(CODE_INVALID_TYPE)                                                                   \
    X(CODE_INVALID_SIZE)                                                                   \
    X(CODE_INVALID_STATE)                                                                  \
    X(CODE_INVALID_OPERATION)                                                              \
    X(CODE_INVALID_TARGET)                                                                 \
    X(CODE_INVALID_ACTION) /* TODO: remove one of INVALID_OPERATION or INVALID_ACTION? */  \
    X(CODE_INVALID_PARAM) /* TODO: rename to CODE_INVALID_ARG? */                          \
    X(CODE_INVALID_DATA)                                                                   \
    X(CODE_INVALID_DATATYPE)                                                               \
    X(CODE_INVALID_ID)                                                                     \
    X(CODE_INVALID_OPTION)                                                                 \
    X(CODE_INVALID_ARGS)                                                                   \
    X(CODE_INVALID_VALUE)                                                                  \
    X(CODE_COLLECTION_EMPTY)                                                               \
    X(CODE_TIMEOUT)                                                                        \
    X(CODE_IO_ERROR)                                                                       \
    X(CODE_OVERFLOW)                                                                       \
    X(CODE_LOCKED)                                                                         \
    X(CODE_REQUIRED)                                                                       \
    X(CODE_ALLOC_FAIL)                                                                     \
    X(CODE_FREE_FAIL)                                                                      \
    X(CODE_MEM_LEAK)                                                                       \
    X(CODE_OPERATION_FAIL)                                                                 \
    X(CODE_CLAIM_FAIL)                                                                     \
    X(CODE_RELEASE_FAIL)                                                                   \
    X(CODE_ALREADY_CLAIMED)                                                                \
    X(CODE_ALREADY_INITIALIZED)                                                            \
    X(CODE_DUPLICATE)                                                                      \
    X(CODE_PARSE_FAIL)                                                                     \
    X(CODE_INIT_FAIL)                                                                      \
    X(CODE_LOAD_FAIL)                                                                      \
    X(CODE_ASSERT_FAIL)                                                                    \
    X(CODE_IRQ_ERROR)                                                                      \
    /* errors related to synchronization mechanisms such as atomic_op, lock, etc. */       \
    X(CODE_SYNC_ERROR)                                                                     \
    X(CODE_RESOURCE_UNAVAILABLE)                                                           \
    X(CODE_OUT_OF_MEMORY)                                                                  \
    X(CODE_RESERVED)                                                                       \
    X(CODE_INDEX_OUT_OF_RANGE)                                                             \
    X(CODE_INVALID_SELECTION)                                                              \
    X(CODE_INVALID_INST)                                                                   \
    X(CODE_KEY_NOT_FOUND)                                                                  \
    X(CODE_KEY_EXISTS)                                                                     \
    X(CODE_VALUE_EXISTS)                                                                   \
    X(CODE_UNIMPLEMENTED)                                                                  \
    X(CODE_UNSUPPORTED)                                                                    \
    X(CODE_UNINITIALIZED)                                                                  \
    X(CODE_CONFIG_ERROR)                                                                   \
    X(CODE_TIMING_ERROR)                                                                   \
    X(CODE_VALIDATION_FAILURE)                                                             \
    X(CODE_PORT_ERROR)                                                                     \
    X(CODE_INVALID_PATH)                                                                   \
    X(CODE_HAL_CAPS_UNSUPPORTED)                                                           \
    X(CODE_OS_CAPS_UNSUPPORTED)                                                            \
    X(CODE_ACCESS_DENIED)                                                                  \
    X(CODE_STREAM_NOT_SEEKABLE)                                                            \
    X(CODE_STREAM_NOT_WRITABLE)                                                            \
    X(CODE_STREAM_NOT_READABLE)                                                            \
    /* network errors */                                                                   \
    X(CODE_NETWORK_ERROR)                                                                  \
    X(CODE_HTTP_ERROR)                                                                     \
    /* GUI errors */                                                                       \
    X(CODE_OUT_OF_BOUNDS)                                                                  \
    X(CODE_READ_ONLY)                                                                      \
    X(CODE_WRITE_ONLY)                                                                     \
    X(CODE_TEST_FAIL)                                                                      \
    X(CODE_STACK_OVERFLOW)                                                                 \
    X(CODE_FORMAT_ERROR)                                                                   \
    X(CODE_TEST_ERROR)                                                                     \
    X(CODE_DISPOSED)                                                                       \
    X(CODE_CORRUPT)                                                                        \
    /* the device at the other end did not acknowledge (I2C: no device at that address) */ \
    X(CODE_NACK)                                                                           \
    /* the device is not there (unplugged or without power). not logged as an error by */  \
    /* whoever returns it: callers that poll can expect it and try again later. */         \
    X(CODE_NOT_CONNECTED)                                                                  \
    /* end of list */

// non-failure codes: positive, counted up from CODE_SUCCESS (0)
#define CODE_NON_FAILURE_LIST(X) \
    X(CODE_PARTIAL_SUCCESS)    \
    X(CODE_UNHANDLED)          \
    X(CODE_HANDLED)            \
    X(CODE_NO_DATA)            \
    X(CODE_NO_CHANGE)          \
    X(CODE_INSUFFICIENT_DATA)  \
    X(CODE_INSUFFICIENT_SPACE) \
    X(CODE_TRUNCATED)          \
    X(CODE_WRAPPED)            \
    X(CODE_IN_PROGRESS)        \
    X(CODE_ALLOCATED)          \
    X(CODE_COMPLETED)          \
    X(CODE_NONE)               \
    /* end of list */

#define __CODE_ENUM_ENTRY(_name) _name,
#define __ENUM_ENTRY(_prefix, _name) _prefix ## _ ## _name,
#define __ENUM_NAME(_prefix, _name) case _prefix ## _ ## _name: return #_name;

// ******** ENUMS ********
typedef enum {
    // failure codes
    __CODE_ERROR_END =  -100,
    CODE_FAILURE_LIST(__CODE_ENUM_ENTRY)
    // one past the last failure code in the list. see the check below.
    __CODE_ERROR_LIST_END,
    CODE_ERROR = -1,

    // success codes
    CODE_SUCCESS = 0,
    // non-failure codes
    CODE_NON_FAILURE_LIST(__CODE_ENUM_ENTRY)
} code_t;

// the failure codes count up from -100 towards CODE_ERROR at -1. one too many and the
// last of them would silently share a value with CODE_ERROR or CODE_SUCCESS: C allows
// that. lower __CODE_ERROR_END when this fires.
_Static_assert(__CODE_ERROR_LIST_END <= CODE_ERROR, "too many failure codes: lower __CODE_ERROR_END");


// TODO: should SUCCESS be result >= CODE_SUCCESS? or we just consider that !FAILURE?
#define SUCCESS (result == CODE_SUCCESS)
#define FAILURE (result < CODE_SUCCESS)
#define IS_FAILURE(_result) (_result < CODE_SUCCESS)
#define IS_SUCCESS(_result) (_result >= CODE_SUCCESS)
#define RETURN_ON_FAILURE if (result < CODE_SUCCESS) return result
#define MSG_ON_FAILURE(msg, ...) if (FAILURE) return error(result, msg, __VA_ARGS__)





typedef enum {
    INITIALIZATION_STATUS_UNINITIALIZED = 0,
    INITIALIZATION_STATUS_INITIALIZING = 1,
    INITIALIZATION_STATUS_INITIALIZED = 2,
    INITIALIZATION_STATUS_ERROR = -1,
} initialization_status_t;

typedef enum {
    BIT_ORDER_LSB = 0,
    BIT_ORDER_MSB = 1,
} bit_order_t;

typedef enum {
    BYTE_ORDER_LSB = 0,
    BYTE_ORDER_MSB = 1,
} byte_order_t;

#define BITS_PER_BYTE 8

// #define NATURAL_BYTE_ORDER BYTE_ORDER_LSB
// #define NATURAL_BIT_ORDER BIT_ORDER_LSB

typedef enum {
    // data order (i.e. bit_order/byte_order) vs index order (0, 1, 2, etc.) relationship is
    // LSB == INDEX_0, MSB == INDEX_[END]
    DATA_ORDER_LSB_INDEX_0 = 0,
    // data order (i.e. bit_order/byte_order) vs index order (0, 1, 2, etc.) relationship is
    // MSB == INDEX_0, LSB == INDEX_[END]
    DATA_ORDER_MSB_INDEX_0 = 1,
    // data order is determined by the system platform's default ordering, which may be LSB or MSB
    DATA_ORDER_SYSTEM = 2, // use the system's default data order
    // the natural data order from a code/engineering, or user config, perspective, which is usually LSB == INDEX_0
    DATA_ORDER_NATURAL = 3, 
} data_order_t;

#define NATURAL_BIT_ORDER(_bit_order) \
    (_bit_order == CFG_SYS_BIT_ORDER ? \
        (_bit_order == BIT_ORDER_LSB ? DATA_ORDER_LSB_INDEX_0 : DATA_ORDER_MSB_INDEX_0) : \
        (_bit_order == BIT_ORDER_LSB ? DATA_ORDER_MSB_INDEX_0 : DATA_ORDER_LSB_INDEX_0))
#define NATURAL_BYTE_ORDER(_byte_order) \
    (_byte_order == CFG_SYS_BYTE_ORDER ? \
        (_byte_order == BYTE_ORDER_LSB ? DATA_ORDER_LSB_INDEX_0 : DATA_ORDER_MSB_INDEX_0) : \
        (_byte_order == BYTE_ORDER_LSB ? DATA_ORDER_MSB_INDEX_0 : DATA_ORDER_LSB_INDEX_0))


typedef enum {
    NUMERAL_SYSTEM_NONE = 0,
    NUMERAL_SYSTEM_BIN_BASE2 = 2,
    NUMERAL_SYSTEM_OCT_BASE8 = 8,
    NUMERAL_SYSTEM_DEC_BASE10 = 10,
    NUMERAL_SYSTEM_HEX_BASE16 = 16,
    NUMERAL_SYSTEM_UNKNOWN = 0xff,
} numeral_system_t;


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

// represents a contiguous block of memory with a starting pointer and size
typedef struct {
    // pointer to the start of the memory block
    void *start;
    // size of the memory block in bytes
    size_t size;
} memblock_t;
#define MEMBLOCK_NULL ((memblock_t){ .start = NULL, .size = 0 })
#define MEMBLOCK(_ptr, _size) ((memblock_t){ .start = _ptr, .size = _size })
#define MEMBLOCK_IS_EMPTY(_block) (_block.start == NULL || _block.size == 0)
#define MEMBLOCK_ALLOC(_size) MEMBLOCK(MALLOC(_size), _size)
#define MEMBLOCK_ALLOC0(_size) MEMBLOCK(MALLOC0(_size), _size)

// a sized array is an array of elements where the size of each element is known, and the number of elements is also known.
// struct layout matches that of memblock_t for easy conversion between the two.
typedef struct {
    // pointer to where the array data starts
    void *data;
    // size of each element in the array
    size_t size;
    // number of elements in the array
    len_t len;
} sized_array_t;

// a typed array is an array of elements where the type of each element is known, and the number of elements is also known.
typedef struct {
    // pointer to where the array data starts
    void *data;
    // datatype of each element in the array
    datatype_t datatype;
    // number of elements in the array
    len_t len;
} typed_array_t;

// TODO: rename or remove, redundant with sized_array_t and typed_array_t? maybe a user wants an array
// with both a known size and datatype for convenience and to not have to calculate size from datatype?
// struct layout matches that of memblock_t for easy conversion between the two.
typedef struct {
    // pointer to where the array data starts
    void *data;
    // size of each element in the array
    size_t size;
    // number of elements in the array
    len_t len;
    // datatype of each element in the array
    datatype_t datatype;
} smart_array_t; 

#define IDGEN_INIT_AT(_start_id) { \
    .__next_id = _start_id \
}
#define IDGEN_INIT IDGEN_INIT_AT(1)

#define IDGEN_CREATE(_name) \
static idgen_t __##_name##_ids = IDGEN_INIT

#define IDGEN_NEXT(_name) idgen_next(&__##_name##_ids)

typedef struct {
    id32_t __next_id;
} idgen_t;


struct __board;

struct __hashtable;

typedef int(*equality_comparer_t)(void *a, void *b);





// #define DECL_TUPLE(_len) \
// typedef struct __tuple##_len { \
//     datatype_t datatype; \
//     tuple_value_t a; \
//     tuple_value_t b; \
//     union { \
//         void *ptr[_len]; \
//         char_t *str[_len]; \
//         bool b[_len]; \
//         uint8_t u8[_len]; \
//         int8_t i8[_len]; \
//         uint8_t u8[_len]; \
//         int16_t i16[_len]; \
//         uint16_t u16[_len]; \
//         int32_t i32[_len]; \
//         uint32_t u32[_len]; \
//         int64_t i64[_len]; \
//         uint64_t u64[_len]; \
//         float f32[_len]; \
//         double f64[_len]; \
//     }; \
// } tuple##_len##_t; \


#define __ADD_ARG1(_type, _prefix) _type _prefix##_a
#define __ADD_ARG2(_type, _prefix) __ADD_ARG1(_type, _prefix), _type _prefix##_b
#define __ADD_ARG3(_type, _prefix) __ADD_ARG2(_type, _prefix), _type _prefix##_c
#define __ADD_ARG4(_type, _prefix) __ADD_ARG3(_type, _prefix), _type _prefix##_d
#define __ADD_ARG5(_type, _prefix) __ADD_ARG4(_type, _prefix), _type _prefix##_e
#define __ADD_ARG6(_type, _prefix) __ADD_ARG5(_type, _prefix), _type _prefix##_f
#define __ADD_ARG7(_type, _prefix) __ADD_ARG6(_type, _prefix), _type _prefix##_g
#define __ADD_ARG8(_type, _prefix) __ADD_ARG7(_type, _prefix), _type _prefix##_h
#define __ADD_ARG9(_type, _prefix) __ADD_ARG8(_type, _prefix), _type _prefix##_i
#define __ADD_ARG10(_type, _prefix) __ADD_ARG9(_type, _prefix), _type _prefix##_j
#define __ADD_ARGS(_len, _type, _prefix) __ADD_ARG##_len(_type, _prefix)

#define __ADD_FIELD1(_type) _type a;
#define __ADD_FIELD2(_type) __ADD_FIELD1(_type) _type b;
#define __ADD_FIELD3(_type) __ADD_FIELD2(_type) _type c;
#define __ADD_FIELD4(_type) __ADD_FIELD3(_type) _type d;
#define __ADD_FIELD5(_type) __ADD_FIELD4(_type) _type e;
#define __ADD_FIELD6(_type) __ADD_FIELD5(_type) _type f;
#define __ADD_FIELD7(_type) __ADD_FIELD6(_type) _type g;
#define __ADD_FIELD8(_type) __ADD_FIELD7(_type) _type h;
#define __ADD_FIELD9(_type) __ADD_FIELD8(_type) _type i;
#define __ADD_FIELD10(_type) __ADD_FIELD9(_type) _type j;
#define __ADD_FIELDS(_len, _type) __ADD_FIELD##_len(_type)


// a boolean-like option type that can be true, false, or null.
// bit0 - VAL: true/false value
// bit1 - NUL: if 1, the option is null and value bit should be ignored. if 0, the value bit is valid.
// bit2 - DEF: an optional default value bit which can be used when the option is not set.
// bit3 - REQ: indicates if the option should be considered "required", 1 for required, 0 for optional.
typedef enum {
    OPT_NULL =                  0b0010, // null option
    OPT_FALSE =                 0b0000, // false option
    OPT_TRUE =                  0b0001, // true option
    OPT_NULL_DEF_FALSE =        0b0010,
    OPT_NULL_DEF_TRUE =         0b0111,
    OPT_NULL_REQ =              0b1010,
    OPT_NULL_REQ_DEF_FALSE =    0b1010,
    OPT_NULL_REQ_DEF_TRUE =     0b1111,
    OPT_REQ =                   0b1000,
    OPT_REQ_DEF_FALSE =         0b1000,
    OPT_REQ_DEF_TRUE =          0b1100,
} opt_value_t;

typedef enum {
    OPT_MASK_VALUE =        0b0001, // mask for the value bit
    OPT_MASK_NULL =         0b0010, // mask for the default value bit
    OPT_MASK_DEF =          0b0100, // mask for the default value bit
    OPT_MASK_REQ =          0b1000, // mask for the required bit
} opt_mask_t;

typedef uint8_t opt_t;

// TODO: eliminate the tuple_value structs below and just use the primitive structs
typedef union {
    void *ptr;
    char_t *str;
    bool bit;
    opt_t opt;
    uint8_t u8;
    int8_t i8;
    int16_t i16;
    uint16_t u16;
    int32_t i32;
    uint32_t u32;
    int64_t i64;
    uint64_t u64;
    float f32;
    double f64;
} primitive_value_t;

typedef struct {
    primitive_value_t min;
    primitive_value_t max;
} primitive_range_t;

typedef union {
    datatype_t datatype;
    primitive_value_t value;
} primitive_t;

typedef union {
    void *ptr;
    char_t *str;
    bool bit;
    uint8_t u8;
    int8_t i8;
    int16_t i16;
    uint16_t u16;
    int32_t i32;
    uint32_t u32;
    int64_t i64;
    uint64_t u64;
    float f32;
    double f64;
} tuple_value_t;

typedef struct {
    datatype_t datatype;
    union {
        void *ptr;
        char_t *str;
        bool bit;
        uint8_t u8;
        int8_t i8;
        int16_t i16;
        uint16_t u16;
        int32_t i32;
        uint32_t u32;
        int64_t i64;
        uint64_t u64;
        float f32;
        double f64;
    };
} tuple_dyn_value_t;

typedef struct {
    datatype_t datatype;
    slen_t len;
    tuple_value_t values[];
} tuple_t;

typedef struct {
    slen_t len;
    tuple_dyn_value_t values[];
} tuple_dyn_t;

#define DECL_TUPLE_DYN(_len) \
typedef struct __tuple_dyn##_len { \
    datatype_t datatype; \
    slen_t len; \
    tuple_dyn_value_t values[_len]; \
    __ADD_FIELDS(_len, tuple_dyn_value_t *) \
} tuple_dyn##_len##_t; \
\
extern tuple_dyn##_len##_t tuple_dyn##_len(__ADD_ARGS(_len, datatype_t, datatype), __ADD_ARGS(_len, void *, value)); \
extern code_t tuple_dyn##_len##_init(tuple_dyn##_len##_t *self, __ADD_ARGS(_len, datatype_t, datatype), __ADD_ARGS(_len, void *, value))

#define DECL_TUPLE_FIXED(_len) \
typedef struct __tuple##_len { \
    datatype_t datatype; \
    slen_t len; \
    tuple_value_t values[_len]; \
    __ADD_FIELDS(_len, tuple_value_t *) \
} tuple##_len##_t; \
\
extern tuple##_len##_t tuple##_len(datatype_t datatype, __ADD_ARGS(_len, void *, value)); \
extern code_t tuple##_len##_init(tuple##_len##_t *self, datatype_t datatype, __ADD_ARGS(_len, void *, value))

DECL_TUPLE_DYN(2);
DECL_TUPLE_FIXED(2);

// extern tuple2_t tuple2(datatype_t datatype, void *a, void *b);
// extern code_t tuple2_init(tuple2_t *self, datatype_t datatype, void *a, void *b);



#define __NUM_ASSIGN1(_field, _type) tuple->values[0].##_field = *(_type*)value_a; tuple->a = &tuple->values[0];
#define __NUM_ASSIGN2(_field, _type) __NUM_ASSIGN1(_field, _type) tuple->values[1].##_field = *(_type*)value_b; tuple->b = &tuple->values[1];
#define __NUM_ASSIGN3(_field, _type) __NUM_ASSIGN2(_field, _type) tuple->values[2].##_field = *(_type*)value_c; tuple->c = &tuple->values[2];
#define __NUM_ASSIGN4(_field, _type) __NUM_ASSIGN3(_field, _type) tuple->values[3].##_field = *(_type*)value_d; tuple->d = &tuple->values[3];
#define __NUM_ASSIGN5(_field, _type) __NUM_ASSIGN4(_field, _type) tuple->values[4].##_field = *(_type*)value_e; tuple->e = &tuple->values[4];
#define __NUM_ASSIGN6(_field, _type) __NUM_ASSIGN5(_field, _type) tuple->values[5].##_field = *(_type*)value_f; tuple->f = &tuple->values[5];
#define __NUM_ASSIGN7(_field, _type) __NUM_ASSIGN6(_field, _type) tuple->values[6].##_field = *(_type*)value_g; tuple->g = &tuple->values[6];
#define __NUM_ASSIGN8(_field, _type) __NUM_ASSIGN7(_field, _type) tuple->values[7].##_field = *(_type*)value_h; tuple->h = &tuple->values[7];
#define __NUM_ASSIGN9(_field, _type) __NUM_ASSIGN8(_field, _type) tuple->values[8].##_field = *(_type*)value_i; tuple->i = &tuple->values[8];
#define __NUM_ASSIGN10(_field, _type) __NUM_ASSIGN9(_field, _type) tuple->values[9].##_field = *(_type*)value_j; tuple->j = &tuple->values[9];
#define __NUM_ASSIGN(_len, _field, _type) __NUM_ASSIGN##_len(_field, _type)

#define __ASSIGN1(_field, _type) tuple->values[0].##_field = _type##value_a; tuple->a = &tuple->values[0];
#define __ASSIGN2(_field, _type) __ASSIGN1(_field, _type) tuple->values[1].##_field = _type##value_b; tuple->b = &tuple->values[1];
#define __ASSIGN3(_field, _type) __ASSIGN2(_field, _type) tuple->values[2].##_field = _type##value_c; tuple->c = &tuple->values[2];
#define __ASSIGN4(_field, _type) __ASSIGN3(_field, _type) tuple->values[3].##_field = _type##value_d; tuple->d = &tuple->values[3];
#define __ASSIGN5(_field, _type) __ASSIGN4(_field, _type) tuple->values[4].##_field = _type##value_e; tuple->e = &tuple->values[4];
#define __ASSIGN6(_field, _type) __ASSIGN5(_field, _type) tuple->values[5].##_field = _type##value_f; tuple->f = &tuple->values[5];
#define __ASSIGN7(_field, _type) __ASSIGN6(_field, _type) tuple->values[6].##_field = _type##value_g; tuple->g = &tuple->values[6];
#define __ASSIGN8(_field, _type) __ASSIGN7(_field, _type) tuple->values[7].##_field = _type##value_h; tuple->h = &tuple->values[7];
#define __ASSIGN9(_field, _type) __ASSIGN8(_field, _type) tuple->values[8].##_field = _type##value_i; tuple->i = &tuple->values[8];
#define __ASSIGN10(_field, _type) __ASSIGN9(_field, _type) tuple->values[9].##_field = _type##value_j; tuple->j = &tuple->values[9];
#define __ASSIGN(_len, _field, _type) __ASSIGN##_len(_field, _type)

#define IMPL_TUPLE(_len) \
tuple##_len##_t tuple2(datatype_t datatype, void *a, void *b) { \
    tuple##_len##_t tuple = {0}; \
    tuple##_len##_init(&tuple, datatype, a, b); \
    return tuple; \
} \
\
code_t tuple##_len##_init(tuple##_len##_t *tuple, datatype_t datatype, __ADD_ARGS(_len, void *, value)) { \
    validatecs(tuple != NULL, CODE_NULL_REF, "tuple##_len##_t_init: tuple is null"); \
    \
    tuple->datatype = datatype; \
    tuple->len = _len; \
    for (int i = 0; i < _len; i++) { \
        tuple->values[i].ptr = NULL; \
    } \
    if (datatype_is_ptr(datatype)) { \
        __ASSIGN(_len, ptr, (void *)); \
    } else if (datatype_is_str(datatype)) { \
        __ASSIGN(_len, str, (char *)); \
    } else if (datatype_is_bool(datatype)) { \
        __NUM_ASSIGN(_len, bit, bool); \
    } else if (datatype_is_int(datatype)) { \
        len_t size = datatype_get_size(datatype, 0, NULL); \
        if (size == 1) { \
            if (datatype_is_signed(datatype)) { \
                __NUM_ASSIGN(_len, i8, int8_t); \
            } else { \
                __NUM_ASSIGN(_len, u8, uint8_t); \
            } \
        } else if (size == 2) { \
            if (datatype_is_signed(datatype)) { \
                __NUM_ASSIGN(_len, i16, int16_t); \
            } else { \
                __NUM_ASSIGN(_len, u16, uint16_t); \
            } \
        } else if (size == 4) { \
            if (datatype_is_signed(datatype)) { \
                __NUM_ASSIGN(_len, i32, int32_t); \
            } else { \
                __NUM_ASSIGN(_len, u32, uint32_t); \
            } \
        } else if (size == 8) { \
            if (datatype_is_signed(datatype)) { \
                __NUM_ASSIGN(_len, i64, int64_t); \
            } else { \
                __NUM_ASSIGN(_len, u64, uint64_t); \
            } \
        } else { \
            return error(CODE_INVALID_DATATYPE, "tuple##_len##: invalid size for datatype=%i", datatype); \
        } \
    } else if (datatype_is_decimal(datatype)) { \
        len_t size = datatype_get_size(datatype, 0, NULL); \
        if (size == 4) { \
            __NUM_ASSIGN(_len, f32, float); \
        } else if (size == 8) { \
            __NUM_ASSIGN(_len, f64, double); \
        } else { \
            return error(CODE_INVALID_DATATYPE, "tuple##_len##: invalid size for datatype=%i", datatype); \
        } \
    } \
    \
    return CODE_SUCCESS; \
}
