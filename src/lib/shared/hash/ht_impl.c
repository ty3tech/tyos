#include "t3/shared/hash.h"
#include "t3/lib/ht/ht.h"




bool hashtable_is_initialized(hashtable_t *self) {
    if (self == NULL || !ht_is_initialized(&self->impl)) {
        return false;
    } else {
        return true;
    }
}

void hashtable_reset(hashtable_t *self) {
    ht_init(&self->impl, &self->config);
}

hashtable_t *hashtable_create(hashtable_config_t *config) {
    hashtable_t *self = mem->alloc(sizeof(hashtable_t));
    hashtable_init(self, config);
    return self;
}

code_t hashtable_init(hashtable_t *self, hashtable_config_t *config) {
    // copy config settings
    self->config = *config;
    if (self->config.mem == NULL) {
        self->config.mem = &mem;
    }
    ht_init(&self->impl, &self->config);
    
    return CODE_SUCCESS;
}

code_t hashtable_set(hashtable_t *self, void *key, void *value) {
    validate(key != NULL);

    len_t prev_count = hashtable_count(self);
    void *result = ht_set(&self->impl, key, value);

    if (result != NULL) {
        if (has_flags(self->config.flags, HASHTABLE_FLAG_CACHE_KEYS)) {
            if (prev_count != hashtable_count(self)) {
                // TODO: expand key cache
            }
            // TODO: cache new key
        }
        return CODE_SUCCESS;
    }
    return CODE_ERROR;
}
    
code_t hashtable_insert(hashtable_t *self, void *key, void *data) {
    validate(key != NULL);
    // TODO: this should throw if key already exists
    return ht_insert(&self->impl, key, data) == NULL ? CODE_ERROR : CODE_SUCCESS;
}

code_t hashtable_replace(hashtable_t *self, void *key, void *value) {
    validate(key != NULL);
    
    return ht_replace(&self->impl, key, value) == NULL ? CODE_ERROR : CODE_SUCCESS;
}

bool hashtable_contains_key(hashtable_t *self, void *key) {
    return ht_contains(&self->impl, key);
}

void *hashtable_get(hashtable_t *self, void *key) {
    return ht_get(&self->impl, key);
}

bool hashtable_try_get(hashtable_t *self, void *key, void **value) {
    // TODO: based on err_on_miss config?
    *value = ht_get(&self->impl, key);
    return *value != NULL;
}

int hashtable_remove(hashtable_t *self, void *key) {
    if (ht_remove(&self->impl, key)) {
        return CODE_SUCCESS;
    } else {
        return CODE_ERROR;
    }
}

// TODO: change these int returns to code_t and translate
int hashtable_dispose(hashtable_t *self) {
    ht_destroy(&self->impl);
    hashtable_reset(self);
    return CODE_SUCCESS;
}

int hashtable_clear(hashtable_t *self, bool free_values, bool free_hashtable) {
    if (self == NULL) {
        return CODE_NULL_REF;
    }

    len_t count;
    if (count > 0) {
        void **keys = hashtable_keys(self, &count);

        if (keys != NULL) {
            for (len_t i = 0; i < count; i++) {
                void *key = keys[i];
                if (key != NULL) {
                    void *value = hashtable_get(self, key);

                    hashtable_remove(self, key);

                    if (free_values && value != NULL) {
                        mem->free(value);
                    }
                }
            }
        }

        mem->free(keys);
    }

    if (free_hashtable) {
        return hashtable_dispose(self);
    } else {
        return CODE_SUCCESS;
    }
}

// TODO: keep a cache of keys and values to avoid reallocating every time
void **hashtable_keys(hashtable_t *self, len_t *out_count) {
    *out_count = hashtable_count(self);
    return (void **)ht_get_keys(&self->impl);
}

// TODO: keep a cache of keys and values to avoid reallocating every time
void **hashtable_values(hashtable_t *self, len_t *out_count) {
    *out_count = hashtable_count(self);
    return (void **)ht_get_values(&self->impl);
}

len_t hashtable_size(hashtable_t *self) {
    return ht_get_size(&self->impl);
}

len_t hashtable_count(hashtable_t *self) {
    return ht_get_len(&self->impl);
}

// void *__enm_next_value(enumerator_t *self) {
//     // TODO: Implement this
//     if (self->current == NULL) {

//     }
//     return NULL;
// }

// enumerator_t *hashtable_enumerate(hashtable_t *self) {
//     // TODO: Implement this
//     enumerator_t *enm = mem->alloc(sizeof(enumerator_t));
//     enm->current = NULL;
//     return enm;
// }