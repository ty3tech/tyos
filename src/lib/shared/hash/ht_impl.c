#include "t3/shared/hash.h"
#include "t3/lib/ht/ht.h"

static hashtable_config_t __def_config = {0};

void hashtable_config_init(hashtable_config_t *self) {
    self->key_type = HASHTABLE_KEY_POINTER;
    self->key_comparer = NULL;
    self->key_hasher = HASHTABLE_DEF_HASH_FN;
    self->impl_flags = HASHTABLE_DEF_FLAGS;
}

hashtable_config_t hashtable_config_default() {
    // we should be able to just return the same instance every time
    // since we copy the values in hashtable_init
    hashtable_config_init(&__def_config);
    return __def_config;
}

bool hashtable_is_initialized(hashtable_t *self) {
    if (self == NULL || self->impl == NULL || !ht_is_initialized(self->impl)) {
        return false;
    } else {
        return true;
    }
}

void hashtable_reset(hashtable_t *self) {
    self->impl = NULL;
    self->count = 0;
}

hashtable_t *hashtable_create(hashtable_config_t *config) {
    hashtable_t *self = talloc(sizeof(hashtable_t));
    self->impl = NULL;
    hashtable_init(self, config);
    return self;
}

code_t hashtable_init(hashtable_t *self, hashtable_config_t *config) {
    // copy config settings
    self->config = *config;
    
    if (self->impl == NULL) {
        self->impl = ht_create(&self->config);
    } else if (!hashtable_is_initialized(self)) {
        ht_init(self->impl, &self->config);
    }

    self->count = 0;

    return CODE_SUCCESS;
}
    
int hashtable_insert(hashtable_t *self, void *key, void *data) {
    // TODO: this should throw if key already exists
    return hashtable_replace(self, key, data);    
}

int hashtable_replace(hashtable_t *self, void *key, void *value) {
    if (key == NULL) {
        return CODE_NULL_REF;
    }
    const char *result = ht_set(self->impl, key, value);
    if (result != NULL) {
        self->count++;
        return CODE_SUCCESS;
    } else {
        return CODE_ERROR;
    }
}

bool hashtable_contains_key(hashtable_t *self, void *key) {
    return ht_contains(self->impl, key);
}

void *hashtable_get(hashtable_t *self, void *key) {
    return ht_get(self->impl, key);
}

bool hashtable_try_get(hashtable_t *self, void *key, void **value) {
    // TODO: based on err_on_miss config?
    *value = ht_get(self->impl, key);
    return *value != NULL;
}

int hashtable_remove(hashtable_t *self, void *key) {
    if (ht_remove(self->impl, key)) {
        self->count--;
        return CODE_SUCCESS;
    } else {
        return CODE_ERROR;
    }
}

// TODO: change these int returns to code_t and translate
int hashtable_dispose(hashtable_t *self) {
    ht_destroy(self->impl);
    hashtable_reset(self);
    return CODE_SUCCESS;
}

int hashtable_dispose_content(hashtable_t *self, bool free_keys, bool free_values, bool free_hashtable) {
    if (self == NULL) {
        return CODE_NULL_REF;
    }

    if (self->count > 0) {
        void **keys = hashtable_keys(self, NULL);

        if (keys != NULL) {
            for (len_t i = 0; i < self->count; i++) {
                void *key = keys[i];
                if (key != NULL) {
                    void *value = hashtable_get(self, key);

                    hashtable_remove(self, key);

                    // if (free_keys) {
                    //     tfree(key);
                    // } 
                    if (free_values && value != NULL) {
                        tfree(value);
                    }
                }
            }
        }
    }

    if (free_hashtable) {
        return hashtable_dispose(self);
    } else {
        self->count = 0;
        return CODE_SUCCESS;
    }
}

void **hashtable_keys(hashtable_t *self, len_t *out_count) {
    *out_count = hashtable_len(self);
    return (void **)ht_get_keys(self->impl);
}

void **hashtable_values(hashtable_t *self, len_t *out_count) {
    *out_count = hashtable_len(self);
    return (void **)ht_get_values(self->impl);
}

size_t hashtable_size(hashtable_t *self) {
    return ht_get_size(self->impl);
}

size_t hashtable_len(hashtable_t *self) {
    return ht_get_len(self->impl);
}

// void *__enm_next_value(enumerator_t *self) {
//     // TODO: Implement this
//     if (self->current == NULL) {

//     }
//     return NULL;
// }

// enumerator_t *hashtable_enumerate(hashtable_t *self) {
//     // TODO: Implement this
//     enumerator_t *enm = talloc(sizeof(enumerator_t));
//     enm->current = NULL;
//     return enm;
// }