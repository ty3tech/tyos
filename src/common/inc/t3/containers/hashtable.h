#pragma once

// https://git.launchpad.net/hashit


#include "t3_common.h"
#include "t3/mem.h"
#include "t3/hash.h"
#include "t3/containers/core.h"
#include "t3/atomic.h"
// #include "t3/lib/common/hash_common.h"
// #include CFG_USR_IMPL_HASHTABLE_INC


#ifndef HASHTABLE_HASH_SIZE
#define HASHTABLE_HASH_SIZE uint64_t
#endif

#define HASHTABLE_INITIAL_CAPACITY_DEF 16  // must not be zero
#define HASHTABLE_INITIAL_CAPACITY_MIN 8

#ifndef HASHTABLE_DEF_FLAGS
#define HASHTABLE_DEF_FLAGS 0
#endif
#ifndef HASHTABLE_DEF_HASH_FN
#define HASHTABLE_DEF_HASH_FN NULL
#endif

typedef enum {
    // TODO: 8/16/32/64-bit integer keys? to support smaller hashtables more efficiently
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
// typedef HASHTABLE_HASH_SIZE(*hashtable_key_hasher_t)(void *key);

extern hashtable_key_comparer_t hash_key_compare_by_ref;
extern hashtable_key_comparer_t hash_key_compare_by_val;
extern hashtable_key_comparer_t hash_key_default_compare;


// TODO: should type and size be necessary? size is only used for integer keys now,
// can we use a union and assume 32bit if integer is set? or if size is set assume integer?
typedef struct __hashtable_config {
    debug_name()
    hashtable_key_type_t key_type;
    hashtable_key_strategy_t key_strategy;
    len_t key_size;
    hashtable_key_comparer_t key_comparer;
    hash_key_fn_t key_hasher;
    void(*on_remove)(void *key, void *value);
    flags8_t impl_flags;
    len_t init_capacity;
    const allocator_t *mem;
#if OS_CAPS(CORE_ATOMIC)
    lock_config_t lock;
#endif
    flags8_t flags;
} hashtable_config_t;

#define HASHTABLE_CONFIG_DEFAULT \
    .key_type = HASHTABLE_KEY_PTR, \
    .key_size = 0, \
    .key_hasher = def_hasher->hash_key, \
    .key_strategy = HASHTABLE_KEY_STRATEGY_CHAINING, \
    .key_comparer = NULL, \
    .on_remove = NULL, \
    .init_capacity = HASHTABLE_INITIAL_CAPACITY_DEF, \
    .impl_flags = HASHTABLE_DEF_FLAGS, \
    LOCK_CONFIG_INC() \
    .flags = HASHTABLE_FLAG_NONE, \
    .mem = ALLOCATOR_DEFAULT
#define HASHTABLE_CONFIG(...) CONFIG(hashtable_config_t, HASHTABLE_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))



typedef struct __hashtable_entry {
    void *key;  // key is NULL if this slot is empty
    void* value;
    struct __hashtable_entry *next;
} hashtable_entry_t;

typedef struct __hashtable {
    hashtable_config_t config;
    hashtable_entry_t *entries;  // hash slots
    size_t capacity;    // size of _entries array
    size_t length;      // number of items in hash table
#if OS_CAPS(CORE_ATOMIC)
    lock_t *lock;  // lock for thread safety
#endif
} hashtable_t;


datatype_t hashtable_key_to_datatype(hashtable_key_type_t key_type);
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
// TODO: to differentiate between remove and delete, see the comments below...
// TODO: hashtable_remove should just remove the entry and free the key (if applicable) but not free the value
extern code_t hashtable_remove(hashtable_t *table, void *key, void **out_removed);
// TODO: hashtable_delete should remove and free the key (if applicable) and value, as opposed to just removing the entry
extern code_t hashtable_delete(hashtable_t *self, void *key);
extern void *hashtable_get(hashtable_t *self, void *key);
extern bool hashtable_contains_key(hashtable_t *self, void *key);
extern bool hashtable_try_get(hashtable_t *self, void *key, void **value);
extern code_t hashtable_dispose(hashtable_t *self, bool free_values);
extern code_t hashtable_clear(hashtable_t *self, bool free_values);
/* Accesors */
extern void **hashtable_get_keys(hashtable_t *self);
extern void **hashtable_get_values(hashtable_t *self);
extern len_t hashtable_get_size(hashtable_t *self);
extern len_t hashtable_get_count(hashtable_t *self);
code_t hashtable_get_iterator(hashtable_t *table, iterator_t *itr, iterator_target_t target, iterator_item_type_t item_type, iterator_dir_t dir);