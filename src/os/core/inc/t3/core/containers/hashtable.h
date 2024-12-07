#pragma once

// https://git.launchpad.net/hashit


#include "t3_common.h"
#include "t3/containers/hashtable.h"
#include "t3/containers/core.h"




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
code_t hashtable_get_iterator(hashtable_t *table, iterator_t *it);

extern void hashtable_config_init(hashtable_config_t *self);
extern hashtable_config_t hashtable_config_default();