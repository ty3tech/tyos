#pragma once


#include "t3/core.h"


typedef uint64_t hash_value_t;

typedef hash_value_t(*hash_key_fn_t)(void *key, len_t key_size);
typedef hash_value_t(*hash_data_fn_t)(void *value, datatype_t datatype, len_t size_hint);


typedef enum {
    HASH_FUNCTION_FNV_1,
    HASH_FUNCTION_FNV_1A,
    HASH_FUNCTION_BOB,
    HASH_FUNCTION_ONE_AT_A_TIME,
} hash_function_t;


typedef struct {
    hash_function_t function;
    hash_key_fn_t hash_key;
    hash_data_fn_t hash_data;
} hasher_t;


const extern hasher_t hashers[];
const extern hasher_t *hasher_fnv_1;
const extern hasher_t *hasher_fnv_1a;
const extern hasher_t *hasher_bob;
const extern hasher_t *hasher_one_at_a_time;
const extern hasher_t *def_hasher;