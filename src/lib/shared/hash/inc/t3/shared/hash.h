#pragma once

// https://git.launchpad.net/hashit


#include "t3_common.h"
#include "t3/lib/common/hash_common.h"
#include CFG_USR_IMPL_HASHTABLE_INC


#ifndef HASHTABLE_DEF_FLAGS
#define HASHTABLE_DEF_FLAGS 0
#endif
#ifndef HASHTABLE_DEF_HASH_FN
#define HASHTABLE_DEF_HASH_FN NULL
#endif



typedef struct __hashtable {
    hashtable_config_t config;
    CFG_USR_IMPL_HASHTABLE impl;
    void **keys_cache;
    void **values_cache;
} hashtable_t;


// TODO: move hashtable into t3/core/containers
// TODO: implement base container on hashtable?

void hashtable_reset(hashtable_t *self);
hashtable_t *hashtable_create(hashtable_config_t *config);
code_t hashtable_init(hashtable_t *self, hashtable_config_t *config);
bool hashtable_is_initialized(hashtable_t *self);
code_t hashtable_insert(hashtable_t *self, void *key, void *value);
code_t hashtable_replace(hashtable_t *self, void *key, void *value);
code_t hashtable_set(hashtable_t *self, void *key, void *value);
int hashtable_remove(hashtable_t *self, void *key);
void *hashtable_get(hashtable_t *self, void *key);
bool hashtable_contains_key(hashtable_t *self, void *key);
bool hashtable_try_get(hashtable_t *self, void *key, void **value);
int hashtable_dispose(hashtable_t *self);
int hashtable_clear(hashtable_t *self, bool free_values, bool free_hashtable);
/* Accesors */
void **hashtable_keys(hashtable_t *self, len_t *out_count);
void **hashtable_values(hashtable_t *self, len_t *out_count);
len_t hashtable_size(hashtable_t *self);
len_t hashtable_count(hashtable_t *self);

void hashtable_config_init(hashtable_config_t *self);
hashtable_config_t hashtable_config_default();