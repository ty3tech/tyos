#pragma once

// https://git.launchpad.net/hashit


#include "t3_common.h"
#include "t3/containers/hashtable.h"
#include "t3/containers/core.h"


#define HASHTABLE_INITIAL_CAPACITY_DEF 16  // must not be zero

#define HASHTABLE_CONFIG(...) (hashtable_config_t){ \
    .key_type = HASHTABLE_KEY_PTR, \
    .key_size = 0, \
    .key_hasher = def_hasher->hash_key, \
    .key_strategy = HASHTABLE_KEY_STRATEGY_LINEAR_PROBE, \
    .key_comparer = NULL, \
    .on_remove = NULL, \
    .init_capacity = HASHTABLE_INITIAL_CAPACITY_DEF, \
    .impl_flags = HASHTABLE_DEF_FLAGS, \
    .flags = HASHTABLE_FLAG_NONE, \
    .mem = mem, \
    ##__VA_ARGS__ \
}
#define HASHTABLE_CONFIG_DEF() HASHTABLE_CONFIG()


#ifndef HASHTABLE_DEF_FLAGS
#define HASHTABLE_DEF_FLAGS 0
#endif
#ifndef HASHTABLE_DEF_HASH_FN
#define HASHTABLE_DEF_HASH_FN NULL
#endif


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
extern code_t hashtable_clear(hashtable_t *self, bool free_values);
/* Accesors */
extern void **hashtable_get_keys(hashtable_t *self);
extern void **hashtable_get_values(hashtable_t *self);
extern len_t hashtable_get_size(hashtable_t *self);
extern len_t hashtable_get_count(hashtable_t *self);
code_t hashtable_get_iterator(hashtable_t *table, iterator_t *itr, iterator_dir_t dir);
