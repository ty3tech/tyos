#pragma once

#include "ids.h"


#ifndef NULL
#ifdef __cplusplus
#define NULL    0
#else
#define NULL    ((void *)0)
#endif
#endif

// ******** PRIMITIVES ********
typedef unsigned int len_t;
typedef unsigned char byte_t;
typedef void* impl_t;
typedef unsigned char inst_num_t;
typedef unsigned int claims_mask_t;


// ******** ENUMS ********
typedef enum {
    // success codes
    CODE_SUCCESS = 0,
    // non-failure codes
    CODE_NO_DATA = 1,
    CODE_TRUNCATED = 2,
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
    CODE_TIMEOUT = -20,
    CODE_OVERFLOW = -21,
    CODE_LOCKED = -22,
    CODE_ALLOC_FAIL = -30,
    CODE_CLAIM_FAIL = -31,
    CODE_INIT_FAIL = -50,
    CODE_RESOURCE_UNAVAILABLE = -51,
    CODE_KEY_NOT_FOUND = -52,
    CODE_KEY_EXISTS = -53,
    CODE_UNIMPLEMENTED = -100,
} code_t;



// ******** STRUCTS ********
typedef struct {
    byte_t *buf;
    len_t size;
} bytes_t;

typedef struct __bytes_queue {
    bytes_t *data;
    struct __bytes_queue *next;
} bytes_queue_t;

typedef struct {
    claims_mask_t mask;
    inst_num_t min_allowed;
    inst_num_t max_allowed;
} hw_claim_t;


struct __board;

typedef void (*event_callback_d)(void *sender, void *args);

typedef struct __event_t {
    len_t subscribers;
    event_callback_d *callbacks;
} event_t;