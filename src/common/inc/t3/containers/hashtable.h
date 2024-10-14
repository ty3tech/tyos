#pragma once

// https://git.launchpad.net/hashit


#include "t3_common.h"
#include "t3/containers/core.h"
// #include "t3/lib/common/hash_common.h"
// #include CFG_USR_IMPL_HASHTABLE_INC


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


// TODO: should type and size be necessary? size is only used for integer keys now,
// can we use a union and assume 32bit if integer is set? or if size is set assume integer?
typedef struct __hashtable_config {
    debug_name();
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



#ifndef HASHTABLE_DEF_FLAGS
#define HASHTABLE_DEF_FLAGS 0
#endif
#ifndef HASHTABLE_DEF_HASH_FN
#define HASHTABLE_DEF_HASH_FN NULL
#endif

typedef struct __hashtable_entry {
    void *key;  // key is NULL if this slot is empty
    void* value;
    struct __hashtable_entry *next;
} hashtable_entry;

typedef struct __hashtable {
    hashtable_config_t config;
    hashtable_entry* entries;  // hash slots
    size_t capacity;    // size of _entries array
    size_t length;      // number of items in hash table
    void **keys_cache;
    void **values_cache;
} hashtable_t;


// Return new hash table iterator (for use with ht_next).


// TODO: move hashtable into t3/core/containers
// TODO: implement base container on hashtable?

extern void hashtable_reset(hashtable_t *self);
extern hashtable_t *hashtable_create(hashtable_config_t *config);
extern code_t hashtable_init(hashtable_t *self, hashtable_config_t *config);
extern bool hashtable_is_initialized(hashtable_t *self);
extern code_t hashtable_insert(hashtable_t *self, void *key, void *value);
extern code_t hashtable_replace(hashtable_t *self, void *key, void *value);
extern code_t hashtable_set(hashtable_t *self, void *key, void *value);
extern code_t hashtable_remove(hashtable_t *self, void *key);
extern void *hashtable_get(hashtable_t *self, void *key);
extern bool hashtable_contains_key(hashtable_t *self, void *key);
extern bool hashtable_try_get(hashtable_t *self, void *key, void **value);
extern code_t hashtable_dispose(hashtable_t *self);
extern code_t hashtable_clear(hashtable_t *self, bool free_values, bool free_hashtable);
/* Accesors */
extern void **hashtable_get_keys(hashtable_t *self);
extern void **hashtable_get_values(hashtable_t *self);
extern len_t hashtable_get_size(hashtable_t *self);
extern len_t hashtable_get_count(hashtable_t *self);
extern iterator_t hashtable_get_iterator(hashtable_t *table);

extern void hashtable_config_init(hashtable_config_t *self);
extern hashtable_config_t hashtable_config_default();