#pragma once

#include "common.h"

#ifndef HASHTABLE_HASH_SIZE
#define HASHTABLE_HASH_SIZE unsigned long
#endif

typedef enum {
    HASHTABLE_KEY_INT,
    HASHTABLE_KEY_STR,
    HASHTABLE_KEY_PTR,
    HASHTABLE_KEY_CUSTOM // TODO: custom delegates to get key bytes?
} hashtable_key_type_t;

typedef enum {
    HASHTABLE_KEY_STRATEGY_CHAINING = 0,
    HASHTABLE_KEY_STRATEGY_LINEAR_PROBE = 1,
} hashtable_key_strategy_t;

#define HASHTABLE_FLAG_NONE 0
#define HASHTABLE_FLAG_CACHE_KEYS 1
#define HASHTABLE_FLAG_CACHE_VALUES 2

typedef int(*hashtable_key_comparer_t)(void *a, void *b);
typedef HASHTABLE_HASH_SIZE(*hashtable_key_hasher_t)(void *key);

extern hashtable_key_comparer_t hash_key_compare_by_ref;
extern hashtable_key_comparer_t hash_key_compare_by_val;
extern hashtable_key_comparer_t hash_key_default_compare;


typedef struct {
    // TODO: should type and size be necessary? size is only used for integer keys now,
    // can we use a union and assume 32bit if integer is set? or if size is set assume integer?
    char *name; // for debugging
    hashtable_key_type_t key_type;
    hashtable_key_strategy_t key_strategy;
    len_t key_size;
    hashtable_key_comparer_t key_comparer;
    hashtable_key_hasher_t key_hasher;
    flags8_t impl_flags;
    len_t size_hint;
    allocator_t *mem;
    flags8_t flags;
} hashtable_config_t;
