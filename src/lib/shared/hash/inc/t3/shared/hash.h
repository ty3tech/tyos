#pragma once

// https://git.launchpad.net/hashit

#include "t3/core.h"
#include "t3/lib/hashit/hashit.h"


#define HASHTABLE_DEF_FLAGS 0
#define HASHTABLE_DEF_HASH_FN NULL


typedef struct {
    void *impl;
    unsigned int count;
} hashtable_t;

typedef int(*hash_key_comparer_t)(void *a, void *b);

extern hash_key_comparer_t hash_key_compare_by_ref;
extern hash_key_comparer_t hash_key_compare_by_val;
extern hash_key_comparer_t hash_key_default_compare;


void hashtable_reset(hashtable_t *self);
hashtable_t *hashtable_create(uint32_t sizehint, size_t keysize, uint32_t(*hfunc)(), hash_key_comparer_t cfunc, unsigned int flags);
code_t hashtable_init(hashtable_t *self, uint32_t sizehint, size_t keysize, uint32_t(*hfunc)(), hash_key_comparer_t cfunc, unsigned int flags);
bool hashtable_is_initialized(hashtable_t *self);
int hashtable_insert(hashtable_t *self, void *key, void *data);
int hashtable_remove(hashtable_t *self, void *key);
int hashtable_replace(hashtable_t *self, void *key, void *newvalue);
void *hashtable_get(hashtable_t *self, void *key);
bool hashtable_contains_key(hashtable_t *self, void *key);
bool hashtable_try_get(hashtable_t *self, void *key, void **value);
int hashtable_dispose(hashtable_t *self);
int hashtable_dispose_content(hashtable_t *self, bool free_keys, bool free_values, bool free_hashtable);
/* Accesors */
void **hashtable_keys(hashtable_t *self);
void **hashtable_values(hashtable_t *self);
size_t hashtable_size(hashtable_t *self);
size_t hashtable_len(hashtable_t *self);